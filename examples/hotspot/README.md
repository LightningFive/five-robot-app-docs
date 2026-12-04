# 独立热点示例

在支持 API 2.19 的 AI Buddy 上先启用系统 Wi-Fi，再打开示例并按中键。手机连接屏幕显示的 SSID，使用屏幕上的 WPA2 密码，浏览器打开 `http://<屏幕上的 IPv4>/`。此热点没有互联网接入。再次按中键关闭热点，左键退出。

包内页面通过 `GET /api` 读取开关状态，通过 `POST /api` 将状态设为 0 或 1。正文和回复均为一个二进制字节，POST 使用 `application/octet-stream`。状态只存于内存，不访问第三方网络。写入响应失败后，页面读取当前状态，避免误判操作结果。

所需权限为 INPUT、DISPLAY_FOREGROUND 和 WIFI_HOTSPOT。单 tick 只处理一条请求。关闭失败可以在设备上按中键再试，应用退出时释放热点。[API 2.19 合同](../../docs/api-2.19.md)
