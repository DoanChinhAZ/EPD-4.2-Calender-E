#include "ble_service.h"
#include "app_config.h"
#include "image_stream.h"
#include "board.h"
#include "app_error.h"
#include "ble.h"
#include "ble_hci.h"
#include "nrf_error.h"
#include "nrf_nvic.h"
#include "nrf_soc.h"
#include "softdevice_handler.h"
#include <string.h>
#include "board.h"

#define SERVICE_UUID 0x0000u
#define COMMAND_UUID 0x0001u
#define DATA_UUID    0x0002u
#define STATUS_UUID  0x0003u
#define NOTIFY_QUEUE_DEPTH APP_NOTIFY_QUEUE_DEPTH

static const ble_uuid128_t base_uuid = {
    {0x01u, 0x00u, 0xD0u, 0xB1u, 0x09u, 0x2Fu, 0x6Fu, 0x8Cu,
     0xDBu, 0x4Fu, 0x15u, 0x1Bu, 0x00u, 0x00u, 0x51u, 0x7Fu}
};

static uint8_t vendor_uuid_type;
static uint16_t service_handle;
static uint16_t connection_handle = BLE_CONN_HANDLE_INVALID;
static ble_gatts_char_handles_t command_handles;
static ble_gatts_char_handles_t data_handles;
static ble_gatts_char_handles_t status_handles;

static protocol_rx_packet_t rx_queue[APP_RX_QUEUE_DEPTH];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_count;
static volatile bool rx_overflow;

typedef struct {
    uint8_t length;
    uint8_t bytes[20];
} notify_packet_t;
static notify_packet_t notify_queue[NOTIFY_QUEUE_DEPTH];
static uint8_t notify_head;
static uint8_t notify_tail;
static uint8_t notify_count;
static bool notify_tx_blocked;
static volatile bool disconnect_abort_pending;
static volatile bool softdevice_events_pending;

static uint8_t advertising_data[21];
static uint8_t scan_response[2u + sizeof(APP_DEVICE_NAME)];
static ble_gap_adv_params_t advertising_parameters;
static bool advertising_active;

static void fatal_check(uint32_t error_code)
{
    APP_ERROR_CHECK(error_code);
}

/* Called by the SoftDevice IRQ. Keep it constant-time: actual BLE/SOC event
 * draining is deferred to ble_service_process() in main context. */
static uint32_t schedule_softdevice_events(void)
{
    softdevice_events_pending = true;
    return NRF_SUCCESS;
}

static void drain_softdevice_events(void)
{
    while (softdevice_events_pending) {
        softdevice_events_pending = false;
        intern_softdevice_events_execute();
    }
}

static void enqueue_rx(uint8_t source, const uint8_t *data, uint16_t length)
{
    if ((length == 0u) || (length > 20u) || (rx_count >= APP_RX_QUEUE_DEPTH)) {
        rx_overflow = true;
        return;
    }
    protocol_rx_packet_t *packet = &rx_queue[rx_head];
    packet->source = source;
    packet->length = (uint8_t)length;
    memcpy(packet->bytes, data, length);
    rx_head = (uint8_t)((rx_head + 1u) % APP_RX_QUEUE_DEPTH);
    ++rx_count;
}

static void advertising_start(void)
{
    const uint32_t result = sd_ble_gap_adv_start(&advertising_parameters);
    if (result == NRF_SUCCESS) {
        advertising_active = true;
    } else if (result != NRF_ERROR_INVALID_STATE) {
        fatal_check(result);
    }
}

static void on_ble_event(ble_evt_t *event)
{
    switch (event->header.evt_id) {
    case BLE_GAP_EVT_CONNECTED:
        advertising_active = false;
        connection_handle = event->evt.gap_evt.conn_handle;
        notify_head = 0u;
        notify_tail = 0u;
        notify_count = 0u;
        notify_tx_blocked = false;
        (void)sd_ble_gatts_sys_attr_set(connection_handle, NULL, 0u, 0u);
        break;
    case BLE_GAP_EVT_DISCONNECTED:
        advertising_active = false;
        connection_handle = BLE_CONN_HANDLE_INVALID;
        rx_head = 0u;
        rx_tail = 0u;
        rx_count = 0u;
        rx_overflow = false;
        notify_head = 0u;
        notify_tail = 0u;
        notify_count = 0u;
        notify_tx_blocked = false;
        disconnect_abort_pending = true;
        advertising_start();
        break;
    case BLE_GAP_EVT_TIMEOUT:
        if (event->evt.gap_evt.params.timeout.src == BLE_GAP_TIMEOUT_SRC_ADVERTISING) {
            advertising_active = false;
        }
        break;
    case BLE_GAP_EVT_SEC_PARAMS_REQUEST:
        (void)sd_ble_gap_sec_params_reply(event->evt.gap_evt.conn_handle,
                                          BLE_GAP_SEC_STATUS_PAIRING_NOT_SUPP,
                                          NULL, NULL);
        break;
    case BLE_GAP_EVT_CONN_PARAM_UPDATE_REQUEST:
        (void)sd_ble_gap_conn_param_update(
            event->evt.gap_evt.conn_handle,
            &event->evt.gap_evt.params.conn_param_update_request.conn_params);
        break;
    case BLE_GATTS_EVT_WRITE: {
        const ble_gatts_evt_write_t *write = &event->evt.gatts_evt.params.write;
        if (write->handle == command_handles.value_handle) {
            enqueue_rx(PROTO_RX_COMMAND, write->data, write->len);
        } else if (write->handle == data_handles.value_handle) {
            enqueue_rx(PROTO_RX_DATA, write->data, write->len);
        }
        break;
    }
    case BLE_EVT_TX_COMPLETE:
        notify_tx_blocked = false;
        break;
    case BLE_GATTS_EVT_SYS_ATTR_MISSING:
        (void)sd_ble_gatts_sys_attr_set(event->evt.gatts_evt.conn_handle, NULL, 0u, 0u);
        break;
    case BLE_EVT_USER_MEM_REQUEST:
        (void)sd_ble_user_mem_reply(event->evt.common_evt.conn_handle, NULL);
        break;
    case BLE_GATTS_EVT_TIMEOUT:
        (void)sd_ble_gap_disconnect(event->evt.gatts_evt.conn_handle,
                                    BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
        break;
    case BLE_GATTC_EVT_TIMEOUT:
        (void)sd_ble_gap_disconnect(event->evt.gattc_evt.conn_handle,
                                    BLE_HCI_REMOTE_USER_TERMINATED_CONNECTION);
        break;
    default:
        break;
    }
}

static void on_system_event(uint32_t event_id)
{
    (void)event_id;
}

static void add_characteristic(uint16_t uuid_value,
                               bool writable,
                               bool notifiable,
                               ble_gatts_char_handles_t *handles)
{
    ble_gatts_char_md_t characteristic_metadata;
    ble_gatts_attr_md_t attribute_metadata;
    ble_gatts_attr_md_t cccd_metadata;
    ble_gatts_attr_t attribute;
    ble_uuid_t uuid;
    memset(&characteristic_metadata, 0, sizeof(characteristic_metadata));
    memset(&attribute_metadata, 0, sizeof(attribute_metadata));
    memset(&cccd_metadata, 0, sizeof(cccd_metadata));
    memset(&attribute, 0, sizeof(attribute));

    characteristic_metadata.char_props.write = writable ? 1u : 0u;
    characteristic_metadata.char_props.write_wo_resp = writable ? 1u : 0u;
    characteristic_metadata.char_props.notify = notifiable ? 1u : 0u;
    if (notifiable) {
        BLE_GAP_CONN_SEC_MODE_SET_OPEN(&cccd_metadata.read_perm);
        BLE_GAP_CONN_SEC_MODE_SET_OPEN(&cccd_metadata.write_perm);
        cccd_metadata.vloc = BLE_GATTS_VLOC_STACK;
        characteristic_metadata.p_cccd_md = &cccd_metadata;
    }

    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&attribute_metadata.read_perm);
    if (writable) {
        BLE_GAP_CONN_SEC_MODE_SET_OPEN(&attribute_metadata.write_perm);
    } else {
        BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&attribute_metadata.write_perm);
    }
    attribute_metadata.vloc = BLE_GATTS_VLOC_STACK;
    attribute_metadata.vlen = 1u;
    uuid.type = vendor_uuid_type;
    uuid.uuid = uuid_value;
    attribute.p_uuid = &uuid;
    attribute.p_attr_md = &attribute_metadata;
    attribute.init_len = 0u;
    attribute.max_len = 20u;
    fatal_check(sd_ble_gatts_characteristic_add(service_handle,
                                                 &characteristic_metadata,
                                                 &attribute,
                                                 handles));
}

static void gap_initialize(void)
{
    ble_gap_conn_sec_mode_t security_mode;
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&security_mode);
    fatal_check(sd_ble_gap_device_name_set(&security_mode,
                                            (const uint8_t *)APP_DEVICE_NAME,
                                            (uint16_t)(sizeof(APP_DEVICE_NAME) - 1u)));

    ble_gap_conn_params_t parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.min_conn_interval = 6u;  /* 7.5 ms */
    parameters.max_conn_interval = 12u; /* 15 ms */
    parameters.slave_latency = 0u;
    parameters.conn_sup_timeout = 400u; /* 4 s */
    fatal_check(sd_ble_gap_ppcp_set(&parameters));
}

static void services_initialize(void)
{
    fatal_check(sd_ble_uuid_vs_add(&base_uuid, &vendor_uuid_type));
    ble_uuid_t service_uuid;
    service_uuid.type = vendor_uuid_type;
    service_uuid.uuid = SERVICE_UUID;
    fatal_check(sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY,
                                          &service_uuid,
                                          &service_handle));
    add_characteristic(COMMAND_UUID, true, false, &command_handles);
    add_characteristic(DATA_UUID, true, false, &data_handles);
    add_characteristic(STATUS_UUID, false, true, &status_handles);
}

static void advertising_initialize(void)
{
    /* Flags + complete 128-bit service UUID. BLE UUIDs are transmitted little-endian. */
    advertising_data[0] = 2u;
    advertising_data[1] = BLE_GAP_AD_TYPE_FLAGS;
    advertising_data[2] = BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE;
    advertising_data[3] = 17u;
    advertising_data[4] = BLE_GAP_AD_TYPE_128BIT_SERVICE_UUID_COMPLETE;
    memcpy(&advertising_data[5], base_uuid.uuid128, 16u);

    const uint8_t name_length = (uint8_t)(sizeof(APP_DEVICE_NAME) - 1u);
    scan_response[0] = (uint8_t)(name_length + 1u);
    scan_response[1] = BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME;
    memcpy(&scan_response[2], APP_DEVICE_NAME, name_length);

    fatal_check(sd_ble_gap_adv_data_set(advertising_data,
                                         sizeof(advertising_data),
                                         scan_response,
                                         (uint8_t)(name_length + 2u)));
    memset(&advertising_parameters, 0, sizeof(advertising_parameters));
    advertising_parameters.type = BLE_GAP_ADV_TYPE_ADV_IND;
    advertising_parameters.fp = BLE_GAP_ADV_FP_ANY;
    advertising_parameters.interval = 320u; /* 200 ms: lower idle current, still quick to discover. */
    advertising_parameters.timeout = APP_ADVERTISING_TIMEOUT_SECONDS;
}

void ble_service_init(void)
{
    rx_head = 0u;
    rx_tail = 0u;
    rx_count = 0u;
    rx_overflow = false;
    notify_head = 0u;
    notify_tail = 0u;
    notify_count = 0u;
    notify_tx_blocked = false;
    disconnect_abort_pending = false;
    softdevice_events_pending = false;
    advertising_active = false;

    nrf_clock_lf_cfg_t clock_lf_cfg = {
        .source = NRF_CLOCK_LF_SRC_RC,
        .rc_ctiv = 16u,
        .rc_temp_ctiv = 2u,
        .xtal_accuracy = 0u
    };
    SOFTDEVICE_HANDLER_INIT(&clock_lf_cfg, schedule_softdevice_events);
    ble_enable_params_t enable_parameters;
    fatal_check(softdevice_enable_get_default_config(0u, 1u, &enable_parameters));
    CHECK_RAM_START_ADDR(0u, 1u);
    fatal_check(softdevice_enable(&enable_parameters));
    fatal_check(softdevice_ble_evt_handler_set(on_ble_event));
    fatal_check(softdevice_sys_evt_handler_set(on_system_event));

    gap_initialize();
    services_initialize();
    advertising_initialize();
    advertising_start();
}

bool ble_service_poll(protocol_rx_packet_t *packet)
{
    if ((packet == 0) || (rx_count == 0u)) {
        return false;
    }
    uint8_t nested = 0u;
    (void)sd_nvic_critical_region_enter(&nested);
    if (rx_count == 0u) {
        (void)sd_nvic_critical_region_exit(nested);
        return false;
    }
    *packet = rx_queue[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1u) % APP_RX_QUEUE_DEPTH);
    --rx_count;
    (void)sd_nvic_critical_region_exit(nested);
    return true;
}

bool ble_service_notify(const uint8_t *data, uint8_t length)
{
    if ((connection_handle == BLE_CONN_HANDLE_INVALID) ||
        (data == NULL) || (length == 0u) || (length > 20u) ||
        (notify_count >= NOTIFY_QUEUE_DEPTH)) {
        return false;
    }
    notify_queue[notify_head].length = length;
    memcpy(notify_queue[notify_head].bytes, data, length);
    notify_head = (uint8_t)((notify_head + 1u) % NOTIFY_QUEUE_DEPTH);
    ++notify_count;
    return true;
}

void ble_service_process(void)
{
    drain_softdevice_events();

    if (board_take_wakeup_event() &&
        (connection_handle == BLE_CONN_HANDLE_INVALID) && !advertising_active) {
        advertising_start();
    }

    if (disconnect_abort_pending) {
        disconnect_abort_pending = false;
        if ((image_stream_state() != IMAGE_STREAM_IDLE)) {
            (void)image_stream_abort();
        }
    }
    if ((connection_handle == BLE_CONN_HANDLE_INVALID) || notify_tx_blocked ||
        (notify_count == 0u)) {
        return;
    }
    notify_packet_t *packet = &notify_queue[notify_tail];
    uint16_t length = packet->length;
    ble_gatts_hvx_params_t parameters;
    memset(&parameters, 0, sizeof(parameters));
    parameters.handle = status_handles.value_handle;
    parameters.type = BLE_GATT_HVX_NOTIFICATION;
    parameters.p_len = &length;
    parameters.p_data = packet->bytes;
    const uint32_t result = sd_ble_gatts_hvx(connection_handle, &parameters);
    if (result == NRF_SUCCESS) {
        notify_tail = (uint8_t)((notify_tail + 1u) % NOTIFY_QUEUE_DEPTH);
        --notify_count;
    } else if (result == BLE_ERROR_NO_TX_PACKETS) {
        notify_tx_blocked = true;
    } else if (result == NRF_ERROR_BUSY) {
        /* Retry from main context after the current SoftDevice procedure finishes. */
        return;
    } else {
        /* Invalid connection/CCCD or malformed packet: drop it so the queue cannot wedge. */
        notify_tail = (uint8_t)((notify_tail + 1u) % NOTIFY_QUEUE_DEPTH);
        --notify_count;
    }
}

bool ble_service_is_connected(void)
{
    return connection_handle != BLE_CONN_HANDLE_INVALID;
}

bool ble_service_take_overflow(void)
{
    uint8_t nested = 0u;
    (void)sd_nvic_critical_region_enter(&nested);
    const bool overflow = rx_overflow;
    rx_overflow = false;
    (void)sd_nvic_critical_region_exit(nested);
    return overflow;
}
