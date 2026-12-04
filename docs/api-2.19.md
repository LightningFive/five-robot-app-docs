# X622 API 2.19 更新说明

API 2.19 新增 **独立 Wi-Fi 热点与本地网页交互**，并包含 API 2.18 的 **48 kHz 包内音频播放**。新应用的清单使用 `api_major: 2` 和 `api_minor: 19`，安装前确认设备固件已支持 API 2.19。包格式仍为 1。API 2.19 宿主也接受 API 2.1～2.18 的既有应用包，既有能力仍以设备固件和权限为准。[API 清单](../api.json)

## 2.19 独立 Wi-Fi 热点

前台应用可以开启 WPA2 热点，在设备上显示本次会话的 Wi-Fi 名称、密码和地址。手机直连后用浏览器打开包内网页，无需路由器、外网或配套手机应用。适合配置参数、导入与导出少量数据，或者让设备和手机共用待办清单。

系统设置中的 Wi-Fi 开关须启用。清单申请 `WIFI_HOTSPOT`（16384），该权限可独立使用。热点独占无线资源，已有的 Wi-Fi、BLE 和 ESP-NOW 会话须先停止。单次会话接入一台客户端，每次成功启动生成新密码。包内网页应将脚本和样式一并内嵌，整份 HTML 限 8 KiB。[数据结构](../sdk/xapp/x622_hotspot.h)

| 接口 | 应用调用顺序 |
| --- | --- |
| `x622_hotspot_start(path, path_bytes, &info, sizeof(info))` | 通常由按键触发。从当前应用包读取 HTML，启动热点、DHCP 和本地 HTTP 服务。返回 0 时显示 `info` 中的连接信息。 |
| `x622_hotspot_receive(&req, sizeof(req))` | 在 `xapp_tick` 中轮询。返回 0 表示空闲，正数是 12 字节请求头加实际正文，负数为错误。缓冲不足时可换大缓冲重读。 |
| `x622_hotspot_reply(req.id, status, body, bytes)` | 收到请求后在有效期内按 ID 回复一次。业务状态码为 200、400、409、500 或 503。过期或已消费的 ID 返回 `X622_ERR_NOT_FOUND`。 |
| `x622_hotspot_stop()` | 关闭服务和热点。返回 0 后更新界面；失败可以重试。应用退出或 WASM 异常时，宿主也会尝试回收。 |

网页读取业务状态用无正文的 `GET /api`，提交数据用 `POST /api`，POST 的 `Content-Type` 必须是 `application/octet-stream`。请求正文和业务回复各限 1024 字节，一次处理一个请求，服务等待回复最多 3 秒。遇到 504 时先读回状态再重试，应用可能已执行写入。完整写入流程可以给业务数据增加修订号，过期写入返回 409。[热点示例](../examples/hotspot/README.md)

## 2.18 包内音频支持 48 kHz

`x622_audio_resource()` 现在可播放包内 **16 kHz 或 48 kHz 单声道** PCM16LE 或长度前缀 Opus。清单需申请 `AUDIO_PLAYBACK`，传入对应的 `sample_rate`，用 `x622_audio_status()` 查看状态和实际采样率。48 kHz 每个 Opus 包最多 1500 字节、960 个解码样本（20 毫秒），16 kHz 的 960 样本对应 60 毫秒。该采样率扩展适用于包内片段，实时 PCM 采集、流式播放和混音分别按原调用规范使用。[公开头文件](../sdk/xapp/x622_xapp.h)

## 相比上一版公开 SDK 同步的其他能力

以下是已有接口的增量，随本次 SDK 同步。部分能力早于 2.19 落地，同为 API 2.17 的较旧固件也可能缺少相应实现。

- **BLE Central 和加密**。用 `ble_open` 的 Central 角色按设备广播名和指定的 GATT UUID 建立连接，需要 `BLE_SCAN` 与 `BLE_ADVERTISE`。宿主另提供 P-256 公钥导出与 ECDH，以及可选的 AES-128-GCM 关联数据解密配置。[BLE 会话](../sdk/xapp/x622_ble_session.h) · [加密描述符](../sdk/xapp/x622_crypto.h)
- **HTTPS 会话与媒体资源调度**。可选会话描述符支持按名称捕获一个 Cookie、同源 HTTPS 复用及窗口式读响应。`media_reserve` 可释放空闲 MP3 解码资源、预留流播放资源，或为长度已知的 HTTPS 音轨分阶段处理，第三种模式需申请私有存储权限。[HTTPS 会话](../sdk/xapp/x622_http_session.h) · [媒体声明](../sdk/xapp/x622_xapp.h)
- **局部绘制与硬件滚屏**。应用可先用 SDK 辅助函数探测原生 A4 图层或滚屏能力，再通过已有的 `gfx_resource` 入口使用。探测结果为 1 时才启用相应功能。[图层数据格式](../sdk/xapp/x622_gfx_layer.h)
- **应用音量与存储错误**。支持独立音量的固件在退出后恢复桌面音量。新版私有文件写满返回 `X622_ERR_STORAGE_FULL`，使用 `X622_ERR_NO_MEMORY` 表示 RAM 不足，应用可据此显示不同提示。[错误码和接口声明](../sdk/xapp/x622_xapp.h)
