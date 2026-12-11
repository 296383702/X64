# 案例一 · 虚拟串口 KMDF —— 六问

> 合上资料自己写；每条不超过三行。

1. **谁要它 / 解决什么需求**：
2. **用户态为什么造不出**：
3. **非零环不可——最少做哪三步**：
4. **代价多大**：
5. **失效怎么兜**（COM 号冲突 / 老软件发 IOCTL_SERIAL_* / 蓝屏与残留）：
6. **对手怎么做的、我们差在哪**（真串口 / Serial.sys / com0com）：

# 踩坑链（症状 → 根因 → 修法）

- 编译报 `C2220` + `C4100 "Length" 未引用` → 警告等级调过、警告当错误 → 两处回调加 `UNREFERENCED_PARAMETER(Length);`
- `devcon status "Root\obj1"` 列出多个 `ROOT\SAMPLE` → devcon 按名字匹配 → 先删旧实例再装
- 装完跑不起来但状态正常 → DbgPrint 默认被 Win10 丢弃 → 改 Debug Print Filter 或走 WinDbg
- 卸载/重装后未复测 → **待补**
