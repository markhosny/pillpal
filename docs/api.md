# PillPal REST API

Base URL: `http://<device-ip>/`  
All JSON endpoints return `Content-Type: application/json`. CORS is open (`*`) for local LAN tools.

## GET `/api/status`

Device health, clock, and alarm snapshot.

**Example response**

```json
{
  "version": "1.0.0",
  "ip": "192.168.1.42",
  "rssi": -61,
  "timeSynced": true,
  "timeUsable": true,
  "wifiConnected": true,
  "alarmState": "idle",
  "pendingDoses": 0,
  "language": "en",
  "uptimeMs": 125000,
  "localTime": "2026-04-08T09:15:02",
  "timezone": {
    "name": "Africa/Cairo",
    "posix": "EET-2EEST,M4.5.5/0,M10.5.4/24"
  },
  "nextDose": {
    "index": 0,
    "hour": 9,
    "minute": 0,
    "name": "Vitamin D"
  }
}
```

`alarmState` is one of: `idle`, `ringing`, `snoozed`.

---

## GET `/api/schedule`

**Example response**

```json
{
  "max": 8,
  "doses": [
    { "enabled": true, "hour": 8, "minute": 0, "name": "Aspirin" },
    { "enabled": false, "hour": 8, "minute": 0, "name": "" }
  ]
}
```

## PUT or POST `/api/schedule`

Replace the full schedule (max 8 doses). Persisted in NVS flash.

**Example request**

```http
PUT /api/schedule HTTP/1.1
Content-Type: application/json

{
  "doses": [
    { "enabled": true, "hour": 8, "minute": 0, "name": "Aspirin" },
    { "enabled": true, "hour": 20, "minute": 30, "name": "Vitamin D" }
  ]
}
```

**Example response:** same shape as GET `/api/schedule`.

**curl**

```bash
curl -X PUT http://192.168.1.42/api/schedule \
  -H 'Content-Type: application/json' \
  -d '{"doses":[{"enabled":true,"hour":8,"minute":0,"name":"Aspirin"}]}'
```

---

## GET `/api/logs`

Bounded ring buffer of taken / missed / snoozed events (newest first).

**Example response**

```json
{
  "count": 2,
  "logs": [
    {
      "kind": "taken",
      "unix": 1775632500,
      "hour": 8,
      "minute": 0,
      "name": "Aspirin",
      "scheduled": "08:00",
      "time": "2026-04-08 08:05",
      "eventTime": "2026-04-08 08:05"
    },
    {
      "kind": "snoozed",
      "unix": 1775631900,
      "hour": 8,
      "minute": 0,
      "name": "Aspirin",
      "scheduled": "08:00",
      "time": "2026-04-08 08:00",
      "eventTime": "2026-04-08 08:00"
    }
  ]
}
```

`kind`: `taken` | `missed` | `snoozed`. `time` / `eventTime` are the actual event timestamp (local); `scheduled` is the dose HH:MM.

---

## Security

No authentication. CORS is open (`*`). Treat as a trusted-LAN device only.

---

## GET `/api/settings` (alias: `/api/timezone`)

```json
{
  "language": "en",
  "timezone": {
    "name": "Africa/Cairo",
    "posix": "EET-2EEST,M4.5.5/0,M10.5.4/24"
  }
}
```

## PUT or POST `/api/settings` (alias: `/api/timezone`)

```json
{
  "language": "ar",
  "timezone": {
    "name": "Africa/Cairo",
    "posix": "EET-2EEST,M4.5.5/0,M10.5.4/24"
  }
}
```

Flat form also accepted: `{ "tzPosix": "EET-2EEST,M4.5.5/0,M10.5.4/24" }`.

---

## Web UI

`GET /` — mobile-friendly English/Arabic page (RTL when Arabic is selected) for editing the schedule, timezone, and viewing logs.
