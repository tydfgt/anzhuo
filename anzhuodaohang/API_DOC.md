# 树莓派统一控制中心 API 文档 v0.2.0

> Base URL: `http://{树莓派IP}:5003`
> Swagger: `http://{IP}:5003/docs` | ReDoc: `http://{IP}:5003/redoc`

---

## 架构概览

```
客户端 → HTTP :5003 → FastAPI ─┬─ GPIO (引脚22/27)
                               ├─ PELCO-D 云台 (/dev/ttySC0)
                               ├─ 音频 (USB声卡 + WebSocket)
                               └─ 海康摄像头 (TCP :9988 → ptz_server → SDK → 摄像头)
                                                        └─ MJPEG :9990
```

- **:5003** — 全部 API（本文档）
- **:8000** — 前端 HTTPS 页面（可选）
- **:9988** — 海康 PTZ 内部命令通道 (C++)
- **:9990** — 海康 MJPEG 实时视频流

---

## API 总览

| 命名空间 | 协议 | 数量 | 说明 |
|----------|------|------|------|
| `GET /` | - | 1 | 服务信息 |
| `GET /api/health` | - | 1 | 模块健康状态 |
| `/api/gpio/*` | GPIO | 4 | 引脚控制 (22/27) |
| `/api/ptz/*` | PELCO-D | 9 | 机器人云台 (串口) |
| `/api/audio/*` | 音频 | 5 | USB声卡播放 |
| `/ws` | WebSocket | 1 | PCM音频流 |
| `/api/camera/*` | 海康SDK | 13 | 摄像头巡检 |

---

## 通用约定

- **成功**: `{"ok": true, ...}` 或 `{"success": true, ...}`
- **失败**: HTTP 4xx/5xx + `{"detail": "错误描述"}`
- **超时**: 巡检类 API 建议超时设 15-30 秒
- **模块不可用**: 返回 503，不影响其他模块

---

## 一、服务信息

### GET /

返回所有可用模块和端点列表。

**响应 (200):**
```json
{
  "service": "树莓派统一控制中心",
  "version": "3.0.0",
  "docs": "/docs",
  "modules": {
    "robot": {
      "health": "/api/health",
      "gpio": "/api/gpio/*",
      "ptz_pelco": "/api/ptz/*",
      "audio": "/api/audio/*",
      "websocket": "/ws"
    },
    "camera_haikang": {
      "status": "/api/camera/status",
      "position": "/api/camera/position",
      "snapshot": "/api/camera/snapshot",
      "ptz": "/api/camera/ptz/{action}",
      "preset": "/api/camera/preset/{action}",
      "point": "/api/camera/point/*",
      "scan": "/api/camera/scan/*"
    }
  }
}
```

### GET /api/health

返回各模块可用状态。

**响应 (200):**
```json
{
  "success": true,
  "data": {
    "service": "unified-control",
    "version": "3.0.0",
    "modules": {
      "gpio": true,
      "pelco": true,
      "audio": true,
      "haikang": true
    },
    "pelco_connected": false,
    "audio_playing": false
  }
}
```

---

## 二、GPIO 控制 `/api/gpio/*`

引脚号: 22, 27 (BCM编号)

### GET /api/gpio/status

获取所有引脚状态。

```bash
curl http://IP:5003/api/gpio/status
```
```json
{
  "success": true,
  "data": {
    "gpio_available": true,
    "pins": [
      {"pin": 22, "state": "LOW"},
      {"pin": 27, "state": "HIGH"}
    ]
  }
}
```

### GET /api/gpio/{pin}

获取单个引脚状态。`pin` ∈ {22, 27}

```bash
curl http://IP:5003/api/gpio/22
```
```json
{"success": true, "data": {"pin": 22, "state": "LOW"}}
```

### POST /api/gpio/{pin}/on

引脚输出高电平。

```bash
curl -X POST http://IP:5003/api/gpio/22/on
```
```json
{"success": true, "data": {"pin": 22, "state": "HIGH"}}
```

### POST /api/gpio/{pin}/off

引脚输出低电平。

```bash
curl -X POST http://IP:5003/api/gpio/22/off
```
```json
{"success": true, "data": {"pin": 22, "state": "LOW"}}
```

**错误 (400):**
```json
{"detail": "无效引脚: 99"}
```

---

## 三、PELCO-D 云台 `/api/ptz/*`

机器人端 PTZ 控制，通过 RS-485 串口 `/dev/ttySC0` 发送 PELCO-D 协议。

### GET /api/ptz/status

串口连接状态。

```json
{
  "success": true,
  "data": {
    "connected": false,
    "port": "/dev/ttySC0",
    "baudrate": 9600
  }
}
```

### POST /api/ptz/connect

打开串口连接。可选 body: `{"port": "/dev/ttySC0", "baudrate": 9600}`

```bash
curl -X POST http://IP:5003/api/ptz/connect -H 'Content-Type: application/json' -d '{}'
```
```json
{"success": true, "message": "串口已连接"}
```

### POST /api/ptz/disconnect

关闭串口连接。

```bash
curl -X POST http://IP:5003/api/ptz/disconnect
```
```json
{"success": true, "message": "串口已断开"}
```

### POST /api/ptz/control

统一云台动作控制。

**Body 参数:**

| 参数 | 类型 | 必填 | 默认 | 说明 |
|------|------|------|------|------|
| `action` | string | ✅ | - | 动作名 |
| `address` | int | ❌ | 1 | 设备地址 |
| `speed` | int | ❌ | 100 | 速度 |
| `preset` | int | ❌ | 1 | 预置位编号 |

**action 可选值:**

| action | 说明 |
|--------|------|
| `up` | 上仰 |
| `down` | 下俯 |
| `left` | 左转 |
| `right` | 右转 |
| `stop` | 停止 |
| `zoom_in` | 变倍拉近 |
| `zoom_out` | 变倍拉远 |
| `wiper_on` | 雨刷开 |
| `wiper_off` | 雨刷关 |
| `set_preset` | 设预置位 |
| `call_preset` | 调预置位 |
| `clear_preset` | 清预置位 |

```bash
curl -X POST http://IP:5003/api/ptz/control \
  -H 'Content-Type: application/json' \
  -d '{"action": "up", "speed": 80}'
```
```json
{"success": true, "message": "up 成功", "data": {"action": "up"}}
```

### POST /api/ptz/pan_tilt

方向速度控制。

**Body:** `{"pan_speed": int, "tilt_speed": int, "address": int?}`

```bash
curl -X POST http://IP:5003/api/ptz/pan_tilt \
  -H 'Content-Type: application/json' \
  -d '{"pan_speed": 0, "tilt_speed": 100}'
```
```json
{"success": true}
```

### POST /api/ptz/zoom

变焦控制。

**Body:** `{"direction": int, "address": int?}`
- direction: 1=拉近, -1=拉远

```bash
curl -X POST http://IP:5003/api/ptz/zoom \
  -H 'Content-Type: application/json' \
  -d '{"direction": 1}'
```

### POST /api/ptz/preset

预置位管理。

**Body:** `{"action": "set"|"call"|"clear", "preset_num": int, "address": int?}`

```bash
curl -X POST http://IP:5003/api/ptz/preset \
  -H 'Content-Type: application/json' \
  -d '{"action": "set", "preset_num": 1}'
```

### POST /api/ptz/aux

辅助功能 (雨刷等)。

**Body:** `{"aux_num": int, "state": bool, "address": int?}`
- aux_num: 1-8

### POST /api/ptz/raw

原始十六进制命令。

**Body:** `{"command": "hex_string"}`

```bash
curl -X POST http://IP:5003/api/ptz/raw \
  -H 'Content-Type: application/json' \
  -d '{"command": "FF0100000000"}'
```

---

## 四、音频 `/api/audio/*`

USB 声卡音频播放，通过 ALSA aplay 输出。浏览器麦克风 → WebSocket → 扬声器。

### GET /api/audio/devices

获取可用 ALSA 播放设备列表。

```bash
curl http://IP:5003/api/audio/devices
```
```json
{
  "devices": [
    {"id": "plughw:3,0", "card": 3, "device": 0, "name": "USB Audio", "description": "USB Audio Device", "is_usb": true}
  ],
  "current": {"device_id": null, "device_name": null, "volume": 1.0, "is_playing": false}
}
```

### POST /api/audio/device

选择播放设备并启动。

**Body:** `{"device_id": "plughw:3,0"}`

```bash
curl -X POST http://IP:5003/api/audio/device \
  -H 'Content-Type: application/json' \
  -d '{"device_id": "plughw:3,0"}'
```
```json
{"status": "ok", "device": {"device_id": "plughw:3,0", "device_name": "USB Audio", "volume": 1.0, "is_playing": true}}
```

### POST /api/audio/volume

设置音量 0.0~1.0。

**Body:** `{"volume": 0.8}`

```bash
curl -X POST http://IP:5003/api/audio/volume \
  -H 'Content-Type: application/json' \
  -d '{"volume": 0.5}'
```
```json
{"status": "ok", "volume": 0.5}
```

### POST /api/audio/stop

停止播放。

```bash
curl -X POST http://IP:5003/api/audio/stop
```
```json
{"status": "ok"}
```

### GET /api/audio/status

播放器状态 + WebSocket 连接数。

```json
{
  "player": {"device_id": "plughw:3,0", "device_name": "USB Audio", "volume": 0.8, "is_playing": true},
  "connections": 1
}
```

---

## 五、WebSocket 音频流

### WS /ws

接收浏览器 PCM 音频数据 (44100Hz, 16-bit, mono, S16_LE)，实时写入 ALSA 播放设备。

**连接示例 (JS):**
```javascript
const ws = new WebSocket('ws://192.168.4.100:5003/ws');
ws.binaryType = 'arraybuffer';
// 将 PCM 数据通过 ws.send(pcmData) 发送
```

---

## 六、海康摄像头 `/api/camera/*`

通过海康 SDK 控制网络云台摄像头，实现巡检抓拍上传。

### GET /api/camera/status

SDK 连接状态。

```bash
curl http://IP:5003/api/camera/status
```
```json
{"ok": true, "response": "OK:userID=0|video=on|jpeg=16549"}
```

### GET /api/camera/position

云台 pan/tilt/zoom（原始值 0~65535）。

```bash
curl http://IP:5003/api/camera/position
```
```json
{"ok": true, "pan": 12807, "tilt": 577, "zoom": 16}
```

### GET /api/camera/snapshot

实时 JPEG 画面，约 5fps。

```bash
curl http://IP:5003/api/camera/snapshot -o preview.jpg
```
返回 `image/jpeg`；无画面时 404。

### GET /api/camera/ptz/{action}

摄像头 PTZ 控制。

| action | 说明 |
|--------|------|
| `up` `down` `left` `right` | 方向 (移动200ms) |
| `ul` `ur` `dl` `dr` | 对角线 |
| `zi` `zo` | 变倍拉近/远 |
| `fn` `ff` | 聚焦近/远 |
| `stop` | 停止 |
| `auto` | 自动巡航 |
| `light_on` `light_off` | 灯光/红外 |
| `wiper_on` `wiper_off` | 雨刷 |

```bash
curl http://IP:5003/api/camera/ptz/up
curl http://IP:5003/api/camera/ptz/zi
curl http://IP:5003/api/camera/ptz/light_on
```
```json
{"ok": true, "response": "OK"}
```

### GET /api/camera/preset/{action}?idx=N

预置点管理。idx ∈ [1, 255]

| action | 说明 |
|--------|------|
| `set` | 保存当前位置为预置点N |
| `goto` | 调用预置点N |
| `clear` | 清除预置点N |

```bash
curl "http://IP:5003/api/camera/preset/set?idx=1"
curl "http://IP:5003/api/camera/preset/goto?idx=1"
```
```json
{"ok": true, "response": "OK"}
```

### POST /api/camera/point/save?name=点名

保存当前 PTZ 位置 + 预置点到本地文件。

**Query:** `name` - 点位名称
**Body (可选):** `{"preset_idx": 1}`

```bash
curl -X POST "http://IP:5003/api/camera/point/save?name=大厅入口" \
  -H 'Content-Type: application/json' \
  -d '{"preset_idx": 1}'
```
```json
{
  "ok": true,
  "action": "created",
  "name": "大厅入口",
  "config": {
    "pan": 12807, "tilt": 577, "zoom": 16,
    "preset_idx": 1, "saved_at": "2026-05-14T10:30:00"
  }
}
```

### POST /api/camera/point/goto/{name}

恢复到已保存点位（自动调预置点）。

```bash
curl -X POST http://IP:5003/api/camera/point/goto/大厅入口
```
```json
{
  "ok": true,
  "point": "大厅入口",
  "config": {"pan": 12807, "tilt": 577, "zoom": 16, "preset_idx": 1, ...},
  "steps": [{"action": "goto_preset_1", "ok": true}]
}
```
404: `{"detail": "点位不存在: xxx"}`

### GET /api/camera/point/list

列出所有已保存点位。

```bash
curl http://IP:5003/api/camera/point/list
```
```json
{
  "ok": true,
  "count": 2,
  "points": {
    "大厅入口": {"pan": 12807, "tilt": 577, "zoom": 16, "preset_idx": 1, "saved_at": "..."},
    "走廊拐角": {"pan": 25000, "tilt": 1200, "zoom": 8, "preset_idx": 2, "saved_at": "..."}
  }
}
```

### DELETE /api/camera/point/{name}

删除点位。

```bash
curl -X DELETE http://IP:5003/api/camera/point/大厅入口
```
```json
{"ok": true, "deleted": "大厅入口"}
```

### POST /api/camera/scan/arrive?point=点名

**🔥 一键巡检**：恢复 PTZ → 稳定2秒 → RTSP抓拍(1280×720) → SSH上传 → 返回信号。

耗时约 4-5 秒。`next_signal: true` 表示车体可去下一点。

```bash
curl -X POST "http://IP:5003/api/camera/scan/arrive?point=大厅入口"
```
```json
{
  "ok": true,
  "point": "大厅入口",
  "file": "capture_20260514_103005.jpg",
  "next_signal": true,
  "steps": [
    {"restore": {"ok": true, "point": "大厅入口", ...}},
    {"stabilize": "ok"},
    {"capture": "/path/record/capture_xxx.jpg"},
    {"upload": {"ok": true, "remote_path": "/root/xunjian/20260514/xxx.jpg", "filename": "xxx.jpg", "server": "8.148.200.227"}}
  ]
}
```

### POST /api/camera/scan/capture

仅拍照上传，不改变 PTZ。

```bash
curl -X POST http://IP:5003/api/camera/scan/capture
```
```json
{"ok": true, "file": "capture_xxx.jpg", "upload": {"ok": true, "remote_path": "..."}}
```

### POST /api/camera/scan/test

自主测试：保存位置→调预置点1→拍照上传。

```bash
curl -X POST http://IP:5003/api/camera/scan/test
```
```json
{"ok": true, "test": "auto_test", "next_signal": true, "steps": [...]}
```

### GET /api/camera/scan/history

当天已上传文件列表。

```bash
curl http://IP:5003/api/camera/scan/history
```
```json
{"ok": true, "date": "20260514", "count": 5, "files": ["20260514_001.jpg", ...]}
```

---

## 七、两种 PTZ 对比

| | PELCO-D `/api/ptz/*` | 海康 SDK `/api/camera/ptz/*` |
|------|------|------|
| **协议** | PELCO-D (RS-485) | 海康 SDK (网络) |
| **方法** | POST + JSON Body | GET + URL Path |
| **速度控制** | ✅ 支持 | ❌ 固定步长 |
| **预置位** | POST `/api/ptz/preset` body | GET `/api/camera/preset/{action}?idx=N` |
| **连接** | 需先 `/api/ptz/connect` | ptz_server 自动管理 |
| **硬件** | 串口云台解码器 | 海康网络摄像头 |

---

## 八、机器人巡检集成示例 (Python)

```python
import requests, time

API = "http://192.168.4.100:5003"

# === 建图阶段 ===
points = ["大厅入口", "走廊拐角", "机房门口"]
for i, name in enumerate(points, 1):
    robot.move_to(name)            # 车体导航到点位
    time.sleep(2)
    requests.get(f"{API}/api/camera/preset/set?idx={i}")
    requests.post(f"{API}/api/camera/point/save?name={name}", json={"preset_idx": i})
    print(f"✓ 已建图: {name}")

# === 巡检阶段 ===
for name in points:
    robot.move_to(name)
    resp = requests.post(f"{API}/api/camera/scan/arrive?point={name}", timeout=30).json()
    if resp.get("next_signal"):
        print(f"✓ {name} → {resp['steps'][-1]['upload']['filename']}")
    else:
        print(f"✗ {name}: 失败")
```

---

## 九、启动与配置

```bash
# 一键启动
cd /home/cedarq/robothouduan && ./start.sh

# 仅后端
./start.sh --no-frontend

# 跳过编译
./start.sh --no-build
```

海康摄像头配置见 `haikang-sdk/ptz_demo/config.json`。
详细海康 API 文档见 `haikang-sdk/ptz_demo/API_DOC.md`。
测试程序: `python3 haikang-sdk/ptz_demo/test_api.py`

---

## 十、错误码速查

| HTTP | 场景 |
|------|------|
| 200 | 成功 |
| 400 | 参数错误 (无效引脚/未知动作/缺少参数) |
| 404 | 资源不存在 (点位/画面) |
| 500 | 内部错误 (抓拍失败/上传失败) |
| 503 | 模块不可用 (GPIO/PELCO/音频/海康未加载) |
