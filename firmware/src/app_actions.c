#include "app_actions.h"

#define ACTION_QUEUE_SIZE 4u
static volatile uint8_t head;
static volatile uint8_t tail;
static volatile uint8_t count;
static app_action_t queue[ACTION_QUEUE_SIZE];

void app_actions_init(void)
{
    head = 0u;
    tail = 0u;
    count = 0u;
}

bool app_actions_push(app_action_t action)
{
    if ((action == APP_ACTION_NONE) || (count >= ACTION_QUEUE_SIZE)) {
        return false;
    }
    queue[head] = action;
    head = (uint8_t)((head + 1u) % ACTION_QUEUE_SIZE);
    ++count;
    return true;
}

bool app_actions_pop(app_action_t *action)
{
    if ((action == 0) || (count == 0u)) {
        return false;
    }
    *action = queue[tail];
    tail = (uint8_t)((tail + 1u) % ACTION_QUEUE_SIZE);
    --count;
    return true;
}
