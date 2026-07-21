# Calendar-E v2.5 Design Language

## Clock geometry

- Canvas: 400×300 landscape.
- Header: y 8–44.
- Divider: y 43–44.
- Clock digits: y 61–164.
- Solar date: y 205–218.
- Ribbon axis: y 216.
- Footer: y 276–289.

Clock digit positions:

```text
hour tens    x=34
hour units   x=99
colon        x=195
minute tens  x=231
minute units x=296
```

## Visual hierarchy

1. Time is the strongest element.
2. Solar date is the secondary anchor.
3. Lunar date and BLE state are utility information.
4. Decorative elements must not compete with the time.
5. Red is used as an accent, not as a full background.

## Localization

The embedded font is ASCII 5×7 to protect Flash/RAM. Vietnamese device text is intentionally rendered without diacritics. Calendar-E Studio uses normal Unicode Vietnamese and English.
