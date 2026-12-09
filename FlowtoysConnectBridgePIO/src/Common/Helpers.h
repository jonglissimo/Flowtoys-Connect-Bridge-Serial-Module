#pragma once

#define DSTR(x) #x
#define XSTR(x) DSTR(x)

#ifndef BRIDGE_VERSION
#define BRIDGE_VERSION "dev"
#endif

#ifndef BOARD_NAME
#define BOARD_NAME "Bridge"
#endif

// Debug output goes through the communication component, which prefixes it
// with "# " on serial so clients can tell it apart from replies.
#define DBG(text) CommunicationComponent::debug(String(text))
#define NDBG(text) CommunicationComponent::debug(getPath() + " : " + String(text))

#define DeclareSingleton(Class) static Class *instance;
#define ImplementSingleton(Class) Class *Class::instance = nullptr;

// Overflow-safe "has `interval` ms passed since `since`".
inline bool elapsed(uint32_t since, uint32_t interval) { return (uint32_t)(millis() - since) >= interval; }

// "a" + "b" -> "a.b", but "" + "b" -> "b"
inline String joinPath(const String &a, const String &b) { return a.length() > 0 ? a + "." + b : b; }

// Identity type, used to stop template argument deduction on a parameter.
template <class T>
struct TypeIdentity
{
    typedef T type;
};
