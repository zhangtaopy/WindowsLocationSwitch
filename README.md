# WindowsLocationSwitch

WindowsLocationSwitch 是一个 C++ 控制台工程，用于通过 Windows 设置应用内部使用的 Capability Access WinRT/COM 接口，切换系统的位置隐私开关。

当前工程针对的位置能力名称是：

```text
location
```

## 支持的开关

当前会设置当前用户维度下的两个位置开关：

| 设置界面文案 | 内部调用 |
| --- | --- |
| 允许应用访问你的位置 | `SetUserGlobalConsent(userSid, value)` |
| 允许桌面应用访问你的位置 | `SetUserAppConsent(userSid, L"NonPackaged", value)` |

其中 `value` 的含义是：

```text
1 = 允许
2 = 拒绝
```

`userSid` 是用户 SID，例如：

```text
S-1-5-21-2175336480-3066947230-3699472562-1001
```

## 编译

使用 Visual Studio 2019 或更新版本打开：

```text
SetLocationSwitch.sln
```

选择 `x64` 配置后编译即可。

也可以在 Developer Command Prompt 中执行：

```bat
MSBuild.exe SetLocationSwitch.sln /p:Configuration=Debug /p:Platform=x64 /m
```

Debug 版本输出路径：

```text
x64\Debug\SetLocationSwitch.exe
```

## 使用方法

开启当前进程用户的两个位置开关：

```bat
SetLocationSwitch.exe on
```

关闭当前进程用户的两个位置开关：

```bat
SetLocationSwitch.exe off
```

指定用户 SID：

```bat
SetLocationSwitch.exe on S-1-5-21-2175336480-3066947230-3699472562-1001
```

支持的开关参数：

```text
on, off, 1, 0, true, false
```

不传 SID 时，程序会自动读取当前进程用户的 SID。

## 实现说明

程序会通过 `RoGetActivationFactory` 获取内部运行时类：

```text
Windows.Internal.CapabilityAccess.Management.CapabilityConsentManager
```

使用的接口 IID：

```text
ef1a89c8-29b1-4ab0-94a7-851b33527a2e
```

随后创建 `location` 能力对应的 `CapabilityConsentManager`，并调用对应 vtable 方法设置权限：

```cpp
CreateCapabilityConsentManager(L"location", &manager);

manager->SetUserGlobalConsent(userSid, value);
manager->SetUserAppConsent(userSid, L"NonPackaged", value);
```

## 注意事项

这个工程依赖 Windows 未公开的内部接口，接口布局和行为可能会随 Windows 版本变化。

如果调用返回失败，程序会输出 HRESULT，方便进一步定位问题。
