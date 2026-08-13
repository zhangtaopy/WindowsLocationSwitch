
#include <inspectable.h>
#include <roapi.h>
#include <sddl.h>
#include <windows.h>
#include <winstring.h>

#include <vector>
#include <iostream>
#include <string>

#pragma comment(lib, "runtimeobject.lib")

namespace
{
constexpr wchar_t kCapabilityConsentManagerClass[] =
    L"Windows.Internal.CapabilityAccess.Management.CapabilityConsentManager";

// The reversed System Settings call receives this as a parameter before it asks
// CapabilityConsentManager to create the per-capability object.
constexpr wchar_t kLocationCapabilityName[] = L"location";
constexpr wchar_t kNonPackagedAppId[] = L"NonPackaged";

struct HStringReference
{
    HSTRING_HEADER header{};
    HSTRING value{};

    HRESULT Create(const wchar_t* text)
    {
        return WindowsCreateStringReference(
            text,
            static_cast<UINT32>(wcslen(text)),
            &header,
            &value);
    }
};

struct __declspec(uuid("ef1a89c8-29b1-4ab0-94a7-851b33527a2e"))
ICapabilityConsentManagerStaticsRaw : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE CreateCapabilityConsentManager(
        HSTRING capabilityName,
        struct ICapabilityConsentManagerRaw** result) = 0;
};

struct ICapabilityConsentManagerRaw : IInspectable
{
    virtual HRESULT STDMETHODCALLTYPE GetSystemGlobalConsent(
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserGlobalConsent(
        HSTRING user,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserGlobalConsentWithConsentId(
        HSTRING user,
        HSTRING consentId,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserNonPackagedConsentForAllUsers(
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserGlobalConsentForSessionActiveUser(
        ULONG sessionId,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserAppConsent(
        HSTRING user,
        HSTRING appId,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserAppConsentWithConsentId(
        HSTRING user,
        HSTRING appId,
        HSTRING consentId,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserAppConsentList(
        HSTRING user,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetSystemGlobalConsent(INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserGlobalConsent(
        HSTRING user,
        INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserGlobalConsentWithConsentId(
        HSTRING user,
        HSTRING consentId,
        INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserGlobalConsentForSessionActiveUser(
        ULONG sessionId,
        INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserAppConsent(
        HSTRING user,
        HSTRING appId,
        INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserAppConsentWithConsentId(
        HSTRING user,
        HSTRING appId,
        HSTRING consentId,
        INT32 value) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetConsent(IInspectable* consent) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetImmutableSystemGlobalConsentPolicy(
        INT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSystemGlobalConsentPolicy(
        INT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserGlobalConsentPolicy(
        HSTRING user,
        INT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetSystemAppConsentPolicy(
        HSTRING appId,
        INT32* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE IsAnyConsentPolicySet(
        HSTRING user,
        BYTE includeAppPolicies,
        BYTE* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetWNFStateNameForChanges(
        ULONGLONG* stateName) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CallingUser(HSTRING* user) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_CallingUser(HSTRING user) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InitializeConsent(BYTE* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_InitializeConsent(BYTE value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InitializeRunFullTrustConsent(
        BYTE* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_InitializeRunFullTrustConsent(
        BYTE value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_CanModifySystemGlobal(BYTE* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetDisplayNameForConsentId(
        HSTRING consentId,
        HSTRING* displayName) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ShowGlobalPrompts(BYTE* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE put_ShowGlobalPrompts(BYTE value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserUnverifiedGlobalConsent(
        HSTRING user,
        IInspectable** result) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetUserUnverifiedGlobalConsent(
        HSTRING user,
        INT32 value) = 0;
};

template <typename T>
void SafeRelease(T*& value)
{
    if (value)
    {
        value->Release();
        value = nullptr;
    }
}

HRESULT GetCapabilityConsentManagerStatics(
    ICapabilityConsentManagerStaticsRaw** statics)
{
    if (!statics)
    {
        return E_POINTER;
    }

    *statics = nullptr;

    HStringReference runtimeClass;
    HRESULT hr = runtimeClass.Create(kCapabilityConsentManagerClass);
    if (FAILED(hr))
    {
        return hr;
    }

    return RoGetActivationFactory(
        runtimeClass.value,
        __uuidof(ICapabilityConsentManagerStaticsRaw),
        reinterpret_cast<void**>(statics));
}

HRESULT SetCamSystemGlobalValueForCapability(
    const wchar_t* capabilityName,
    bool enabled)
{
    if (!capabilityName)
    {
        return E_INVALIDARG;
    }

    HStringReference capability;
    HRESULT hr = capability.Create(capabilityName);
    if (FAILED(hr))
    {
        return hr;
    }

    ICapabilityConsentManagerStaticsRaw* statics = nullptr;
    ICapabilityConsentManagerRaw* consentManager = nullptr;

    hr = GetCapabilityConsentManagerStatics(&statics);
    if (SUCCEEDED(hr))
    {
        hr = statics->CreateCapabilityConsentManager(
            capability.value,
            &consentManager);
    }

    if (SUCCEEDED(hr) && consentManager)
    {
        hr = consentManager->SetSystemGlobalConsent(enabled ? 1 : 2);
    }

    SafeRelease(consentManager);
    SafeRelease(statics);
    return hr;
}

HRESULT CreateCapabilityConsentManagerForCapability(
    const wchar_t* capabilityName,
    ICapabilityConsentManagerRaw** consentManager)
{
    if (!capabilityName || !consentManager)
    {
        return E_INVALIDARG;
    }

    *consentManager = nullptr;

    HStringReference capability;
    HRESULT hr = capability.Create(capabilityName);
    if (FAILED(hr))
    {
        return hr;
    }

    ICapabilityConsentManagerStaticsRaw* statics = nullptr;
    hr = GetCapabilityConsentManagerStatics(&statics);
    if (SUCCEEDED(hr))
    {
        hr = statics->CreateCapabilityConsentManager(
            capability.value,
            consentManager);
    }

    SafeRelease(statics);
    return hr;
}

HRESULT SetLocationUserGlobalValueForCapability(
    const wchar_t* capabilityName,
    const wchar_t* userSid,
    bool enabled)
{
    if (!userSid)
    {
        return E_INVALIDARG;
    }

    HStringReference user;
    HRESULT hr = user.Create(userSid);
    if (FAILED(hr))
    {
        return hr;
    }

    ICapabilityConsentManagerRaw* consentManager = nullptr;
    hr = CreateCapabilityConsentManagerForCapability(
        capabilityName,
        &consentManager);

    if (SUCCEEDED(hr) && consentManager)
    {
        hr = consentManager->SetUserGlobalConsent(
            user.value,
            enabled ? 1 : 2);
    }

    SafeRelease(consentManager);
    return hr;
}

HRESULT SetLocationDesktopGlobalValueForCapability(
    const wchar_t* capabilityName,
    const wchar_t* userSid,
    bool enabled)
{
    if (!capabilityName || !userSid)
    {
        return E_INVALIDARG;
    }

    HStringReference user;
    HRESULT hr = user.Create(userSid);
    if (FAILED(hr))
    {
        return hr;
    }

    HStringReference appId;
    hr = appId.Create(kNonPackagedAppId);
    if (FAILED(hr))
    {
        return hr;
    }

    ICapabilityConsentManagerRaw* consentManager = nullptr;
    hr = CreateCapabilityConsentManagerForCapability(
        capabilityName,
        &consentManager);

    if (SUCCEEDED(hr) && consentManager)
    {
        hr = consentManager->SetUserAppConsent(
            user.value,
            appId.value,
            enabled ? 1 : 2);
    }

    SafeRelease(consentManager);
    return hr;
}

HRESULT SetLocationUserSwitchesForCapability(
    const wchar_t* capabilityName,
    const wchar_t* userSid,
    bool enabled)
{
    HRESULT hr = SetLocationUserGlobalValueForCapability(
        capabilityName,
        userSid,
        enabled);
    if (FAILED(hr))
    {
        return hr;
    }

    return SetLocationDesktopGlobalValueForCapability(
        capabilityName,
        userSid,
        enabled);
}

std::wstring GetCurrentUserSidString()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
    {
        return {};
    }

    DWORD tokenSize = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &tokenSize);
    std::vector<BYTE> buffer(tokenSize);

    std::wstring sid;
    if (GetTokenInformation(token, TokenUser, buffer.data(), tokenSize, &tokenSize))
    {
        auto* tokenUser = reinterpret_cast<TOKEN_USER*>(buffer.data());
        wchar_t* sidText = nullptr;
        if (ConvertSidToStringSidW(tokenUser->User.Sid, &sidText))
        {
            sid = sidText;
            LocalFree(sidText);
        }
    }

    CloseHandle(token);
    return sid;
}
}

bool SetCamSystemGlobalValue(bool enabled)
{
    HRESULT initHr = RoInitialize(RO_INIT_MULTITHREADED);
    const bool initialized =
        SUCCEEDED(initHr) || initHr == RPC_E_CHANGED_MODE;

    HRESULT hr = initialized
        ? SetCamSystemGlobalValueForCapability(kLocationCapabilityName, enabled)
        : initHr;

    if (SUCCEEDED(initHr))
    {
        RoUninitialize();
    }

    return SUCCEEDED(hr);
}

bool SetLocationUserGlobalValue(const wchar_t* userSid, bool enabled)
{
    HRESULT initHr = RoInitialize(RO_INIT_MULTITHREADED);
    const bool initialized =
        SUCCEEDED(initHr) || initHr == RPC_E_CHANGED_MODE;

    HRESULT hr = initialized
        ? SetLocationUserGlobalValueForCapability(
            kLocationCapabilityName,
            userSid,
            enabled)
        : initHr;

    if (SUCCEEDED(initHr))
    {
        RoUninitialize();
    }

    return SUCCEEDED(hr);
}

HRESULT SetLocationDesktopGlobalValueHr(const wchar_t* userSid, bool enabled)
{
    HRESULT initHr = RoInitialize(RO_INIT_MULTITHREADED);
    const bool initialized =
        SUCCEEDED(initHr) || initHr == RPC_E_CHANGED_MODE;

    HRESULT hr = initialized
        ? SetLocationDesktopGlobalValueForCapability(
            kLocationCapabilityName,
            userSid,
            enabled)
        : initHr;

    if (SUCCEEDED(initHr))
    {
        RoUninitialize();
    }

    return hr;
}

bool SetLocationDesktopGlobalValue(const wchar_t* userSid, bool enabled)
{
    return SUCCEEDED(SetLocationDesktopGlobalValueHr(userSid, enabled));
}

bool SetLocationUserSwitches(const wchar_t* userSid, bool enabled)
{
    HRESULT initHr = RoInitialize(RO_INIT_MULTITHREADED);
    const bool initialized =
        SUCCEEDED(initHr) || initHr == RPC_E_CHANGED_MODE;

    HRESULT hr = initialized
        ? SetLocationUserSwitchesForCapability(
            kLocationCapabilityName,
            userSid,
            enabled)
        : initHr;

    if (SUCCEEDED(initHr))
    {
        RoUninitialize();
    }

    return SUCCEEDED(hr);
}

HRESULT SetLocationUserSwitchesHr(const wchar_t* userSid, bool enabled)
{
    HRESULT initHr = RoInitialize(RO_INIT_MULTITHREADED);
    const bool initialized =
        SUCCEEDED(initHr) || initHr == RPC_E_CHANGED_MODE;

    HRESULT hr = initialized
        ? SetLocationUserSwitchesForCapability(
            kLocationCapabilityName,
            userSid,
            enabled)
        : initHr;

    if (SUCCEEDED(initHr))
    {
        RoUninitialize();
    }

    return hr;
}

int wmain(int argc, wchar_t* argv[])
{
    if (argc < 2 || argc > 3)
    {
        std::wcerr << L"Usage: SetLocationSwitch.exe <on|off|1|0> [user-sid]\n";
        return 2;
    }

    std::wstring arg = argv[1];
    bool enabled = false;

    if (arg == L"on" || arg == L"ON" || arg == L"1" || arg == L"true")
    {
        enabled = true;
    }
    else if (arg == L"off" || arg == L"OFF" || arg == L"0" || arg == L"false")
    {
        enabled = false;
    }
    else
    {
        std::wcerr << L"Usage: SetLocationSwitch.exe <on|off|1|0> [user-sid]\n";
        return 2;
    }

    std::wstring sid = argc == 3 ? argv[2] : GetCurrentUserSidString();
    if (sid.empty())
    {
        std::wcerr << L"Failed to query current user SID.\n";
        return 1;
    }

    if (!SetCamSystemGlobalValue(enabled))
    {
        std::wcerr << L"SetCamSystemGlobalValue failed.\n";
        return 1;
    }

    HRESULT hr = SetLocationUserSwitchesHr(sid.c_str(), enabled);
    if (FAILED(hr))
    {
        std::wcerr << L"SetLocationUserSwitches failed: 0x"
            << std::hex << static_cast<unsigned long>(hr) << L"\n";
        return 1;
    }

    std::wcout << L"SetLocationUserSwitches succeeded for " << sid << L".\n";
    return 0;
}
