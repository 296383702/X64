# X64

Windows 驱动学习档案。每个案例一个目录：源码 + 踩坑 + 六问。

## 案例

| 目录 | 内容 | 状态 |
|---|---|---|
| case-01-obj1-virtual-serial | 虚拟串口 KMDF：设备对象 + 符号链接 + 队列 + 读写回环 | 读写闭环已验；卸载重装待复测 |
| case-02-ob-callback | 句柄保护：ObRegisterCallbacks 削 DesiredAccess | 进程/线程三环验收已过（11-06） |
| case-k12-producer-consumer | 生产消费框架：定时器 DPC + 系统线程 + 自旋锁队列 | VM 两轮起停验收过；拷问账留档（11-22） |
| case-03-callback-monitor | 回调监控驱动：进程/线程/注册表回调（OB 复用），只记不拦 | AC1–AC6 全过（12-01） |

## 案例一 · 验证记录

- 装：`devcon install obj1.inf "Root\obj1"` → `Driver is running.`
- 跑：`Project1.exe` → `WriteFile 5 / ReadFile 5 / data=[hello]`
- 环境：VS2019 + WDK 10.0.19041，测试签名（testsigning）

## 目录约定

- `case-XX-*/`：一个案例一个目录，保持原始工程布局，可直接用 VS 打开
- 每个案例里的 `notes.md`：六问 + 踩坑链（症状 → 根因 → 修法）
