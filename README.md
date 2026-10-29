# X64

Windows 驱动学习档案。每个案例一个目录：源码 + 踩坑 + 六问。

## 案例

| 目录 | 内容 | 状态 |
|---|---|---|
| case-01-obj1-virtual-serial | 虚拟串口 KMDF：设备对象 + 符号链接 + 队列 + 读写回环 | 读写闭环已验；卸载重装待复测 |

## 案例一 · 验证记录

- 装：`devcon install obj1.inf "Root\obj1"` → `Driver is running.`
- 跑：`Project1.exe` → `WriteFile 5 / ReadFile 5 / data=[hello]`
- 环境：VS2019 + WDK 10.0.19041，测试签名（testsigning）

## 目录约定

- `case-XX-*/`：一个案例一个目录，保持原始工程布局，可直接用 VS 打开
- 每个案例里的 `notes.md`：六问 + 踩坑链（症状 → 根因 → 修法）
