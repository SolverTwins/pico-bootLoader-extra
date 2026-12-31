/*
 * mini-MAME: enough of MAME's driver interface to build its arcade drivers for
 * an RP2350, unchanged or nearly so.
 *
 * MAME's own names are kept, so that a driver (mame/) reads as it does there;
 * what is behind them is written for this: no dynamic tag maps, no sound
 * streams, no cached tilemaps. The main differences:
 *   - memory comes from two pools (mm_alloc), freed all at once when a game is
 *     left;
 *   - the CPUs take turns every scanline (or a part of one, see
 *     set_maximum_quantum), and timers are looked at between turns;
 *   - the picture is drawn in strips: screen_update() is called with a small
 *     cliprect and a bitmap that only holds that much (video.cpp);
 *   - sound chips are only registers and timers here; what is written to them
 *     goes, timestamped, to synth.cpp, which may run on the other core.
 */
#ifndef MM_EMU_H
#define MM_EMU_H

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <tuple>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

#include "mm_port.h"
#include "z80.h"
#include "m6809.h"
#include "hd63701.h"
#undef M6809_IRQ_LINE
#undef M6809_FIRQ_LINE
#undef CLEAR_LINE
#undef ASSERT_LINE
#undef INPUT_LINE_NMI
enum { M6809_IRQ_LINE = 0, M6809_FIRQ_LINE = 1 };

using u8 = uint8_t; using u16 = uint16_t; using u32 = uint32_t; using u64 = uint64_t;
using s8 = int8_t; using s16 = int16_t; using s32 = int32_t; using s64 = int64_t;
using offs_t = u32; using pen_t = u32; using indirect_pen_t = u16; using device_timer_id = u32;

/* --- memory --------------------------------------------------------------- */
enum { MM_HOT = 0, /* SRAM while there is any */ MM_COLD /* PSRAM */ };
extern "C" void *mm_alloc(size_t bytes, int where); /* cleared */
extern "C" void mm_fatal(const char *what, const char *detail);

#define ATTR_COLD
#define ATTR_HOT
#define ATTR_UNUSED __attribute__((unused))
#define NAME(x) x, #x
#define FUNC(...) &__VA_ARGS__, #__VA_ARGS__
#define logerror(...) ((void)0)
#define popmessage(...) ((void)0)
#define osd_printf_debug(...) ((void)0)
#define osd_printf_info(...) ((void)0)
#define emu_fatalerror(...) 0
#define fatalerror(...) mm_fatal("driver", "fatalerror")
#define LOG(...) ((void)0)
#define LOGMASKED(...) ((void)0)
#undef M_PI_
#define M_PI_ 3.14159265358979323846

template <typename T, typename U> constexpr T BIT(T x, U n) { return (x >> n) & T(1); }
template <typename T, typename U, typename V> constexpr T BIT(T x, U n, V w) { return (x >> n) & T((1u << w) - 1); }
template <typename T, typename U> constexpr T bitswap_(T v, U b) { return BIT(v, b); }
template <typename T, typename U, typename... V> constexpr T bitswap_(T v, U b, V... c)
{ return (BIT(v, b) << sizeof...(c)) | bitswap_(v, c...); }
template <typename T, typename... U> constexpr T bitswap(T v, U... b) { return bitswap_(v, b...); }
template <unsigned B, typename T, typename... U> constexpr T bitswap(T v, U... b) { return bitswap_(v, b...); }
template <typename T> constexpr T make_bitmask(unsigned n) { return T((1ull << n) - 1); }
template <typename T, typename U> constexpr T *downcast_(U *p) { return static_cast<T *>(p); }
template <typename T, typename U> constexpr T downcast(U &p) { return static_cast<T>(p); }
template <typename T, typename U> constexpr T downcast(U *p) { return static_cast<T>(p); }
#define COMBINE_DATA(p) (*(p) = (*(p) & ~mem_mask) | (data & mem_mask))
#define ACCESSING_BITS_0_7 ((mem_mask & 0x00ffu) != 0)
#define ACCESSING_BITS_8_15 ((mem_mask & 0xff00u) != 0)
inline u16 get_u16be(const void *p) { const u8 *b = static_cast<const u8 *>(p); return u16((b[0] << 8) | b[1]); } inline s16 get_s16be(const void *p) { return s16(get_u16be(p)); } inline u32 get_u32be(const void *p) { return (u32(get_u16be(p)) << 16) | get_u16be(static_cast<const u8 *>(p) + 2); } inline u32 get_u24be(const void *p) { const u8 *b = static_cast<const u8 *>(p); return u32((b[0] << 16) | (b[1] << 8) | b[2]); }
inline u16 get_u16le(const void *p) { const u8 *b = static_cast<const u8 *>(p); return u16(b[0] | (b[1] << 8)); } inline void put_u16be(void *p, u16 v) { u8 *b = static_cast<u8 *>(p); b[0] = u8(v >> 8); b[1] = u8(v); }
constexpr u16 swapendian_int16(u16 v) { return __builtin_bswap16(v); }
#define ARRAY_LENGTH(a) std::size(a)
enum endianness_t { ENDIANNESS_LITTLE, ENDIANNESS_BIG };
/* the host and the board are little-endian: bytes of a word in place */
#define BYTE_XOR_BE(a) ((a) ^ 1)
#define BYTE_XOR_LE(a) (a)

/* --- time ------------------------------------------------------------------ */
class XTAL
{
public:
	constexpr explicit XTAL(double v) : m(v) {}
	constexpr double dvalue() const { return m; }
	constexpr u32 value() const { return u32(m + 1e-3); }
	template <typename T> constexpr XTAL operator/(T d) const { return XTAL(m / double(d)); }
	template <typename T> constexpr XTAL operator*(T d) const { return XTAL(m * double(d)); }
	constexpr operator u32() const { return value(); }
private:
	double m;
};
constexpr XTAL operator""_MHz_XTAL(long double v) { return XTAL(double(v) * 1e6); }
constexpr XTAL operator""_MHz_XTAL(unsigned long long v) { return XTAL(double(v) * 1e6); }
constexpr XTAL operator""_kHz_XTAL(long double v) { return XTAL(double(v) * 1e3); }
constexpr XTAL operator""_kHz_XTAL(unsigned long long v) { return XTAL(double(v) * 1e3); }
constexpr u32 clk_(u32 v) { return v; }
constexpr u32 clk_(const XTAL &x) { return x.value(); }
constexpr u32 operator""_KiB(unsigned long long v) { return u32(v * 1024); }

/* picoseconds: 106 days */
class attotime
{
public:
	s64 ps;
	constexpr attotime(s64 p = 0) : ps(p) {}
	static const attotime never, zero;
	static constexpr attotime from_hz(double hz) { return hz > 0 ? attotime(s64(1e12 / hz + 0.5)) : attotime(INT64_MAX); }
	static constexpr attotime from_hz(u32 hz) { return from_hz(double(hz)); }
	static constexpr attotime from_hz(int hz) { return from_hz(double(hz)); }
	static constexpr attotime from_hz(const XTAL &x) { return from_hz(x.dvalue()); }
	static constexpr attotime from_ticks(u64 n, u32 clk) { return attotime(s64(double(n) * 1e12 / clk + 0.5)); }
	static constexpr attotime from_ticks(u64 n, const XTAL &x) { return attotime(s64(double(n) * 1e12 / x.dvalue() + 0.5)); }
	static constexpr attotime from_nsec(s64 n) { return attotime(n * 1000); }
	static constexpr attotime from_usec(s64 n) { return attotime(n * 1000000); }
	static constexpr attotime from_msec(s64 n) { return attotime(n * 1000000000); }
	static constexpr attotime from_seconds(s64 n) { return attotime(n * 1000000000000); }
	constexpr bool is_never() const { return ps == INT64_MAX; }
	constexpr bool is_zero() const { return ps == 0; }
	u64 as_ticks(u32 clk) const { return u64(double(ps) * clk / 1e12); }
	double as_double() const { return double(ps) / 1e12; }
	constexpr attotime operator+(attotime b) const { return is_never() || b.is_never() ? attotime(INT64_MAX) : attotime(ps + b.ps); }
	constexpr attotime operator-(attotime b) const { return attotime(ps - b.ps); }
	constexpr attotime operator*(u32 n) const { return attotime(ps * s64(n)); } constexpr attotime operator*(int n) const { return attotime(ps * n); }
	constexpr attotime operator/(int n) const { return attotime(ps / n); }
	constexpr bool operator<(attotime b) const { return ps < b.ps; }
	constexpr bool operator>(attotime b) const { return ps > b.ps; }
};
using attoseconds_t = attotime;
inline const attotime attotime::never(INT64_MAX), attotime::zero(0);
template <typename T> inline u32 hz_(T v) { return clk_(v); }
#define ATTOSECONDS_IN_USEC(x) attotime(s64((x) * 1000000.0))
#define HZ_TO_ATTOSECONDS(x) attotime::from_hz(x)

/* --- functions of any shape, called one way --------------------------------- */
enum class read_or_write { READ = 1, WRITE = 2, READWRITE = 3 };
class device_t; class running_machine; class machine_config; class address_map; class address_space; class cpu_device;
class memory_bank; class memory_region; class memory_share; class ioport_port; class screen_device; class palette_device;
class gfxdecode_device; class gfx_element; class emu_timer; class driver_device; class finder_base;

struct mm_fn
{
	void *obj = nullptr;
	u32 (*call)(const mm_fn &, offs_t, u32 data, u32 mask) = nullptr;
	void *mf[2] = {nullptr, nullptr};
	u32 operator()(offs_t o, u32 d, u32 m) const { return call(*this, o, d, m); }
	explicit operator bool() const { return call != nullptr; }
};
struct mm_bind : mm_fn /* one whose object is still a tag */
{
	device_t *base = nullptr;
	const char *tag = nullptr;
	void *(*cast)(device_t *) = nullptr;
	void resolve();
};
template <typename A> struct is_ofs_ : std::bool_constant<std::is_same_v<std::decay_t<A>, u32>> {};
template <typename C, typename R, typename PMF, typename... A> struct mm_thunk
{
	static inline __attribute__((always_inline)) u32 go(C *o, PMF f, offs_t ofs, u32 d, u32 m)
	{
		if constexpr (std::is_void_v<R>) { inv(o, f, ofs, d, m); return 0; }
		else return u32(inv(o, f, ofs, d, m));
	}
	static inline __attribute__((always_inline)) R inv(C *o, PMF f, offs_t ofs, u32 d, u32 m);
	static u32 MM_HOTF(call)(const mm_fn &h, offs_t ofs, u32 d, u32 m)
	{
		PMF f; memcpy((void *)&f, h.mf, sizeof f);
		return go(static_cast<C *>(h.obj), f, ofs, d, m);
	}
};
template <typename C, typename R, typename PMF, typename... A>
inline R mm_thunk<C, R, PMF, A...>::inv(C *o, PMF f, offs_t ofs, u32 d, u32 m)
{
	using T = std::tuple<std::decay_t<A>...>;
	if constexpr (sizeof...(A) == 0) return (o->*f)();
	else if constexpr (sizeof...(A) == 1)
	{
		using P = std::tuple_element_t<0, T>;
		if constexpr (is_ofs_<P>::value) return (o->*f)(ofs);
		else return (o->*f)(P(d));
	}
	else if constexpr (sizeof...(A) == 2)
	{
		using P = std::tuple_element_t<1, T>;
		if constexpr (std::is_void_v<R>) return (o->*f)(std::tuple_element_t<0, T>(ofs), P(d));
		else return (o->*f)(std::tuple_element_t<0, T>(ofs), P(m));
	}
	else return (o->*f)(std::tuple_element_t<0, T>(ofs), std::tuple_element_t<1, T>(d), std::tuple_element_t<2, T>(m));
}
template <typename C, typename R, typename... A> void mm_set(mm_fn &h, R (C::*f)(A...))
{
	using PMF = R (C::*)(A...);
	static_assert(sizeof f <= sizeof h.mf);
	h.call = &mm_thunk<C, R, PMF, A...>::call; memcpy(h.mf, (const void *)&f, sizeof f);
}
template <typename C, typename R, typename... A> void mm_set(mm_fn &h, R (C::*f)(A...) const)
{
	using PMF = R (C::*)(A...) const;
	h.call = &mm_thunk<C, R, PMF, A...>::call; memcpy(h.mf, (const void *)&f, sizeof f);
}
template <typename F> struct mm_class_of;
template <typename C, typename M> struct mm_class_of<M C::*> { using type = C; };
template <typename F> void mm_set_functor(mm_fn &h, F &&f)
{
	using T = std::decay_t<F>;
	T *p = new (mm_alloc(sizeof(T), MM_HOT)) T(std::forward<F>(f));
	mm_set(h, &T::operator()); h.obj = p;
}
template <typename C> void *mm_cast(device_t *d) { return static_cast<C *>(d); }

/* --- finders ---------------------------------------------------------------- */
class finder_base
{
public:
	finder_base(device_t &base, const char *tag);
	virtual ~finder_base() {}
	virtual void findit() = 0;
	const char *tag() const { return m_tag; }
	const char *finder_tag() const { return m_tag; }
	void set_tag(const char *t); /* looked for from the device being configured, as MAME does */
	template <typename T> void set_tag(T &&f, std::enable_if_t<std::is_class_v<std::decay_t<T>>> * = nullptr) { m_tag = f.finder_tag(); m_base = &f.finder_base_device(); }
	device_t &finder_base_device() const { return *m_base; }
	static constexpr const char *DUMMY_TAG = "finder_dummy_tag";
	finder_base *m_next; bool m_isdev = false;
protected:
	device_t *m_base;
	const char *m_tag;
};
const char *mm_strf(const char *fmt, int n);

template <class T, bool Req> class device_finder : public finder_base
{
public:
	device_finder(device_t &base, const char *tag = DUMMY_TAG) : finder_base(base, tag) { m_isdev = true; }
	void findit() override;
	T *target() const { return m_p; }
	operator T *() const { return m_p; }
	T *operator->() const { return m_p; }
	T &operator*() const { return *m_p; }
	bool found() const { return m_p != nullptr; }
	explicit operator bool() const { return m_p != nullptr; }
	template <class U> device_finder &operator=(U *p) { m_p = p; return *this; }
	void set(T *p) { m_p = p; }
	device_finder &operator=(T &p) { m_p = &p; return *this; }
	T *m_p = nullptr;
};
template <class T> using required_device = device_finder<T, true>;
template <class T> using optional_device = device_finder<T, false>;

template <class T, unsigned N> class finder_array
{
public:
	template <typename... X> finder_array(device_t &base, std::array<const char *, N> const &tags, X &&... x)
		: finder_array(std::make_index_sequence<N>(), base, tags, std::forward<X>(x)...) {}
	template <typename... X> finder_array(device_t &base, const char *fmt, unsigned start, X &&... x)
		: finder_array(std::make_index_sequence<N>(), base, fmt, start, std::forward<X>(x)...) {}
	template <typename... X> finder_array(device_t &base, const char *const (&tags)[N], X &&... x)
		: finder_array(std::make_index_sequence<N>(), base, tags, std::forward<X>(x)...) {}
	T &operator[](unsigned i) { return m[i]; }
	const T &operator[](unsigned i) const { return m[i]; }
	T *begin() { return m; }
	T *end() { return m + N; }
	static constexpr unsigned size() { return N; }
private:
	template <size_t... I, typename... X> finder_array(std::index_sequence<I...>, device_t &base, const char *fmt, unsigned start, X &&... x)
		: m{T(base, mm_strf(fmt, start + I), x...)...} {}
	template <size_t... I, typename... X> finder_array(std::index_sequence<I...>, device_t &base, const char *const (&tags)[N], X &&... x)
		: m{T(base, tags[I], x...)...} {}
	template <size_t... I, typename... X> finder_array(std::index_sequence<I...>, device_t &base, std::array<const char *, N> const &tags, X &&... x)
		: m{T(base, tags[I], x...)...} {}
	T m[N];
};
template <class T, unsigned N> using required_device_array = finder_array<device_finder<T, true>, N>;
template <class T, unsigned N> using optional_device_array = finder_array<device_finder<T, false>, N>;

class memory_bank
{
public:
	const char *m_tag = nullptr; device_t *m_owner = nullptr;
	u8 **m_entries = nullptr; int m_nentries = 0, m_cur = -1; u8 *m_base = nullptr;
	struct ref { address_space *sp; u16 first, count; u32 ofs; bool w; ref *next; } *m_refs = nullptr;
	memory_bank *m_next = nullptr;
	void configure_entry(int n, void *base);
	void configure_entries(int start, int n, void *base, size_t stride);
	void set_entry(int n);
	int entry() const { return m_cur; }
	void set_base(void *b);
	u8 *base() const { return m_base; }
	void patch();
};
template <bool Req> class bank_finder : public finder_base
{
public:
	bank_finder(device_t &base, const char *tag) : finder_base(base, tag) {}
	void findit() override;
	memory_bank *operator->() const { return m_p; }
	operator memory_bank *() const { return m_p; }
	memory_bank *target() const { return m_p; }
	bool found() const { return m_p != nullptr; }
	memory_bank *m_p = nullptr;
};
using required_memory_bank = bank_finder<true>;
using optional_memory_bank = bank_finder<false>;
using memory_bank_creator = bank_finder<true>;
template <unsigned N> using required_memory_bank_array = finder_array<required_memory_bank, N>;
template <unsigned N> using optional_memory_bank_array = finder_array<optional_memory_bank, N>;

class memory_region
{
public:
	const char *m_name = nullptr; u8 *m_base = nullptr; u32 m_bytes = 0; u8 m_width = 1; u32 m_flags = 0; memory_region *m_next = nullptr; bool m_hot = false;
	u8 *base() const { return m_base; }
	u32 bytes() const { return m_bytes; }
	const char *name() const { return m_name; }
	u8 as_u8(offs_t o) const { return m_base[o]; }
};
template <bool Req> class region_finder : public finder_base
{
public:
	region_finder(device_t &base, const char *tag) : finder_base(base, tag) {}
	void findit() override;
	memory_region *operator->() const { return m_p; }
	operator memory_region *() const { return m_p; }
	bool found() const { return m_p != nullptr; }
	memory_region *m_p = nullptr;
};
using required_memory_region = region_finder<true>;
using optional_memory_region = region_finder<false>;
template <class T, bool Req> class region_ptr_finder : public finder_base
{
public:
	region_ptr_finder(device_t &base, const char *tag, size_t = 0) : finder_base(base, tag) {}
	void findit() override;
	T *target() const { return m_p; }
	operator T *() const { return m_p; }
	T &operator[](int i) const { return m_p[i]; }
	bool found() const { return m_p != nullptr; }
	size_t length() const { return m_n; }
	size_t bytes() const { return m_n * sizeof(T); }
	T *begin() const { return m_p; }
	T *end() const { return m_p + m_n; }
	T *m_p = nullptr; size_t m_n = 0;
};
template <class T> using required_region_ptr = region_ptr_finder<T, true>;
template <class T> using optional_region_ptr = region_ptr_finder<T, false>;
template <class T, unsigned N> using required_region_ptr_array = finder_array<required_region_ptr<T>, N>; template <class T, unsigned N> using optional_region_ptr_array = finder_array<optional_region_ptr<T>, N>;

class memory_share
{
public:
	const char *m_tag = nullptr; device_t *m_owner = nullptr; void *m_ptr = nullptr; size_t m_bytes = 0; u8 m_width = 8; bool m_bigend = false; memory_share *m_next = nullptr;
	void *ptr() const { return m_ptr; }
	size_t bytes() const { return m_bytes; }
};
template <class T, bool Req> class share_finder : public finder_base
{
public:
	share_finder(device_t &base, const char *tag, size_t = 0) : finder_base(base, tag) {}
	void findit() override;
	T *target() const { return m_p; }
	operator T *() const { return m_p; }
	T &operator[](int i) const { return m_p[i]; }
	T *operator->() const { return m_p; }
	bool found() const { return m_p != nullptr; }
	explicit operator bool() const { return m_p != nullptr; }
	size_t bytes() const { return m_n; }
	size_t length() const { return m_n / sizeof(T); }
	T *m_p = nullptr; size_t m_n = 0;
};
template <class T> using required_shared_ptr = share_finder<T, true>;
template <class T> using optional_shared_ptr = share_finder<T, false>;
template <class T, unsigned N> using required_shared_ptr_array = finder_array<required_shared_ptr<T>, N>;
template <class T, unsigned N> using optional_shared_ptr_array = finder_array<optional_shared_ptr<T>, N>;
template <class T> class memory_share_creator : public share_finder<T, true>
{
public:
	memory_share_creator(device_t &base, const char *tag, size_t bytes, endianness_t);
};
template <class T, unsigned N> using memory_share_array_creator = finder_array<memory_share_creator<T>, N>;
template <class T> std::enable_if_t<std::is_array<T>::value, std::unique_ptr<T>> make_unique_clear(size_t n) { using E = std::remove_extent_t<T>; E *p = new E[n]; memset(static_cast<void *>(p), 0, n * sizeof(E)); return std::unique_ptr<T>(p); }

/* --- inputs ------------------------------------------------------------------ */
typedef u32 ioport_value;
#include "ioport.h"
template <bool Req> class ioport_finder : public finder_base
{
public:
	ioport_finder(device_t &base, const char *tag) : finder_base(base, tag) {}
	void findit() override;
	ioport_port *operator->() const { return m_p; }
	operator ioport_port *() const { return m_p; }
	bool found() const { return m_p != nullptr; }
	u32 read_safe(u32 d) const { return m_p ? m_p->read() : d; }
	ioport_port *m_p = nullptr;
};
using required_ioport = ioport_finder<true>;
using optional_ioport = ioport_finder<false>;
template <unsigned N> using required_ioport_array = finder_array<required_ioport, N>;
template <unsigned N> using optional_ioport_array = finder_array<optional_ioport, N>;

/* --- devices ------------------------------------------------------------------- */
struct device_type_impl { const char *shortname; };
using device_type = const device_type_impl &;

class device_t
{
public:
	device_t(const machine_config &mc, device_type, const char *tag, device_t *owner, u32 clock);
	virtual ~device_t() {}
	static void *operator new(size_t n) { return mm_alloc(n, MM_HOT); }
	static void operator delete(void *) {}
	const char *tag() const { return m_tag; }          /* full: "audio:cpu"; the root's is "" */
	const char *basetag() const { const char *p = strrchr(m_tag, ':'); return p ? p + 1 : m_tag; }
	device_t *owner() const { return m_owner; }
	running_machine &machine() const;
	u32 clock() const { return m_clock; }
	void set_clock(u32 c) { m_clock = c; clock_changed(); }
	void set_clock(const XTAL &x) { set_clock(x.value()); }
	virtual int daisy_state() { return 0; } virtual bool daisy_served() { return daisy_state() & 1; } virtual int daisy_ack() { return 0xff; } virtual void daisy_reti() {} /* 1: being served, 2: it asks */
	void set_unscaled_clock(u32 c) { set_clock(c); }
	void set_unscaled_clock(const XTAL &x) { set_clock(x.value()); }
	void set_clock_scale(double) {}
	attotime clocks_to_attotime(u64 n) const { return attotime::from_ticks(n, m_clock); }
	memory_region *memregion(const char *tag) const;
	memory_share *memshare(const char *tag) const;
	memory_bank *membank(const char *tag, bool create = true) const;
	ioport_port *ioport(const char *tag) const;
	device_t *subdevice(const char *tag) const;
	template <class T> T *subdevice(const char *tag) const { return static_cast<T *>(subdevice(tag)); }
	template <class T> T *siblingdevice(const char *tag) const { return static_cast<T *>(m_owner->subdevice(tag)); }
	void reset() { device_reset(); }
	void start() { device_start(); } bool started() const { return true; } device_t &device() { return *this; } virtual void device_post_load() {}
	cpu_device &execute();
	device_t &save_item_dummy() { return *this; }
	template <typename... A> void save_item(A &&...) {}
	template <typename... A> void save_pointer(A &&...) {}
	/* timer_alloc(FUNC(cls::cb), this) */
	template <class C> emu_timer *timer_alloc(void (C::*cb)(s32), const char *, void *); emu_timer *timer_alloc(class timer_expired_delegate d); virtual void device_clock_changed() {}
	static constexpr int TIMER_NONE = 0;
	virtual void device_start() {}
	virtual void device_reset() {}
	virtual void device_config_complete() {}
	virtual void device_post_config() {} /* after every device exists, before any starts */
	virtual void device_add_mconfig(machine_config &) {}
	virtual void clock_changed() {}
	virtual cpu_device *as_cpu() { return nullptr; }
	class device_gfx_interface *m_gfxif = nullptr;
	virtual void frame_end(int samples) {}
	const char *m_tag; device_t *m_owner; u32 m_clock;
	device_t *m_next = nullptr; finder_base *m_finders = nullptr; bool m_removed = false, m_isgfx = false, m_ispal = false, m_isspk = false, m_ispass = false;
	/* an address map waiting for the start */
	typedef void (*map_thunk)(void *obj, void *const *mf, address_map &);
	struct map_ref { void *obj = nullptr; map_thunk call = nullptr; void *mf[2]; device_t *dev = nullptr; } m_map[4];
	void remove_addrmap(int space) { m_map[space] = map_ref(); }
	template <class C> void set_addrmap(int space, void (C::*f)(address_map &));
	template <class C> void set_addrmap(int space, void (C::*f)(address_map &), const char *) { set_addrmap(space, f); }
	/* sound outputs: input is ignored but for the panning of a speaker */
	struct route { int output; const char *target; device_t *base; float gain; route *next; device_t *dev; int in; } *m_routes = nullptr;
	device_t &add_route(int output, const char *target, double gain, int input = 0);
	template <class T> auto add_route(int output, T &f, double gain, int input = 0) -> decltype(f.finder_tag(), *this)
	{ return add_route(output, f.finder_tag(), gain, input); }
	device_t &add_route(int output, device_t &mixer, double gain, int, int input) { add_route(output, "", gain); m_routes->dev = &mixer; m_routes->in = input; return *this; } /* the board's own mixer */
	template <class T> auto add_route(int output, T &mixer, double gain) -> std::enable_if_t<std::is_base_of_v<device_t, T>, device_t &> { return add_route(output, static_cast<device_t &>(mixer), gain, 0, 0); }
	device_t &reset_routes() { m_routes = nullptr; return *this; }
};
#define ALL_OUTPUTS (-1)
#define AUTO_ALLOC_INPUT 0
#define DISCRETE_OUTPUT_ 0

class machine_config
{
public:
	device_t *current_device() const { return m_cur; }
	machine_config &replace() { m_replace = true; return *this; }
	void device_remove(const char *tag);
	machine_config &set_maximum_quantum(attotime q) { m_quantum = q; return *this; }
	template <class T> machine_config &set_perfect_quantum(T &&) { m_quantum = attotime::from_usec(16); return *this; }
	device_t *m_cur = nullptr, *m_root = nullptr;
	bool m_replace = false; attotime m_quantum{0};
	void add(device_t *d);
};
template <class T> struct device_creator : device_type_impl
{
	constexpr device_creator(const char *n) : device_type_impl{n} {}
	template <typename... A> T &operator()(machine_config &mc, const char *tag, A &&... a) const
	{ T *d = new T(mc, tag, mc.current_device(), std::forward<A>(a)...); mc.add(d); return *d; }
	template <class U, bool R, typename... A> T &operator()(machine_config &mc, device_finder<U, R> &f, A &&... a) const
	{ T &d = (*this)(mc, f.finder_tag(), std::forward<A>(a)...); f.m_p = &d; return d; }
};
#define DERIVED_CLOCK(n, d) ((0xff000000u) | ((n) << 12) | (d))
#define DEVICE_SELF ""
#define DEVICE_SELF_OWNER "^"
struct device_missing_dependencies {};
#define DECLARE_DEVICE_TYPE(N, C) class C; extern const device_creator<C> N;
#define DECLARE_DEVICE_TYPE_NS(N, NS, C) extern const device_creator<NS::C> N;
#define DEFINE_DEVICE_TYPE(N, C, s, l) const device_creator<C> N(s);
#define DEFINE_DEVICE_TYPE_PRIVATE(N, B, C, s, l) const device_creator<C> N(s);

/* callbacks between devices */
class devcb
{
public:
	devcb(device_t &owner) : m_owner(&owner) {} devcb(device_t &owner, u32 d) : m_default(d), m_owner(&owner) {}
	struct item { mm_bind fn; u8 kind; u8 inv; s8 shift; u32 mask; int line, state; item *next; };
	enum { K_FN, K_LINE, K_PORT, K_CONST, K_NOP, K_BANK, K_LINESTATE };
	class binder
	{
	public:
		binder(devcb &c, item *i) : cb(c), it(i) {}
		binder &invert() { it->inv ^= 1; return *this; }
		binder &exor(u32 x) { it->inv = 1; return *this; }
		binder &mask(u32 m) { it->mask = m; return *this; }
		binder &rshift(int n) { it->shift = s8(n); return *this; }
		binder &lshift(int n) { it->shift = s8(-n); return *this; }
		binder &bit(int n) { it->shift = s8(n); it->mask = 1; return *this; }
		template <typename... A> binder append(A &&... a) { return cb.append(std::forward<A>(a)...); }
		template <typename... A> binder append_inputline(A &&... a) { return cb.append_inputline(std::forward<A>(a)...); }
	private:
		devcb &cb; item *it;
	};
	template <typename... A> binder set(A &&... a) { m_items = nullptr; return append(std::forward<A>(a)...); }
	template <typename... A> binder set_inputline(A &&... a) { m_items = nullptr; return append_inputline(std::forward<A>(a)...); }
	template <class C, typename F> binder append(F C::*f, const char *) { item *i = add(K_FN); bindf(i->fn, m_owner_cfg(), nullptr, f); return binder(*this, i); }
	template <class C, typename F> binder append(const char *tag, F C::*f, const char *) { item *i = add(K_FN); bindf(i->fn, m_owner_cfg(), tag, f); return binder(*this, i); }
	template <class U, bool R, class C, typename F> binder append(const device_finder<U, R> &d, F C::*f, const char *)
	{ item *i = add(K_FN); bindf(i->fn, &d.finder_base_device(), d.finder_tag(), f); return binder(*this, i); }
	template <class C, typename F> binder append(device_t &d, F C::*f, const char *) { item *i = add(K_FN); bindf(i->fn, &d, nullptr, f); return binder(*this, i); }
	template <typename L, typename = decltype(&std::decay_t<L>::operator())> binder append(L &&l, const char * = nullptr)
	{ item *i = add(K_FN); mm_set_functor(i->fn, std::forward<L>(l)); return binder(*this, i); }
	binder append_inputline(const char *tag, int line) { item *i = add(K_LINE); i->fn.base = m_owner_cfg(); i->fn.tag = tag; i->line = line; return binder(*this, i); }
	template <class U, bool R> binder append_inputline(const device_finder<U, R> &d, int line)
	{ item *i = add(K_LINE); i->fn.base = &d.finder_base_device(); i->fn.tag = d.finder_tag(); i->line = line; return binder(*this, i); }
	template <typename T> binder append_inputline(T &&d, int line, int state) { binder b = append_inputline(d, line); last()->kind = K_LINESTATE; last()->state = state; return b; }
	binder set_ioport(const char *tag) { m_items = nullptr; item *i = add(K_PORT); i->fn.base = m_owner_cfg(); i->fn.tag = tag; return binder(*this, i); }
	struct ref /* what MAME's bind() gives */
	{
		devcb &c;
		template <typename... A> binder set(A &&... a) { return c.set(std::forward<A>(a)...); } template <typename... A> binder append(A &&... a) { return c.append(std::forward<A>(a)...); }
		template <typename... A> binder set_inputline(A &&... a) { return c.set_inputline(std::forward<A>(a)...); } template <typename... A> binder append_inputline(A &&... a) { return c.append_inputline(std::forward<A>(a)...); }
		template <typename... A> binder set_ioport(A &&... a) { return c.set_ioport(std::forward<A>(a)...); } binder set_constant(u32 v) { return c.set_constant(v); } void set_nop() { c.set_nop(); }
		template <typename... A> binder set_membank(A &&... a) { return c.set_membank(std::forward<A>(a)...); }
	};
	ref bind() { return ref{*this}; }
	binder set_constant(u32 v) { m_items = nullptr; item *i = add(K_CONST); i->state = int(v); return binder(*this, i); }
	void set_nop() { m_items = nullptr; } binder set_output(const char *) { return set([](offs_t, u8) {}); }
	template <bool Q> binder set_membank(const bank_finder<Q> &b) { m_items = nullptr; item *i = add(K_BANK); i->fn.base = &b.finder_base_device(); i->fn.tag = b.finder_tag(); return binder(*this, i); }
	binder set_membank(const char *t) { m_items = nullptr; item *i = add(K_BANK); i->fn.base = m_owner_cfg(); i->fn.tag = t; return binder(*this, i); }
	void resolve(); void resolve_safe(u32 d = 0) { m_default = d; resolve(); }
	bool isnull() const { return m_items == nullptr; }
	bool isunset() const { return m_items == nullptr; }
	u32 read(offs_t o = 0, u32 mask = ~0u);
	void write(offs_t o, u32 data, u32 mask = ~0u);
	void operator()(int state) { if (m_items) write(0, u32(state)); }
	void operator()(offs_t o, u8 data) { if (m_items) write(o, data); } void operator()(offs_t o, u8 data, u32 mask) { if (m_items) write(o, data, mask); }
	u32 operator()(offs_t o) { return read(o); }
	u32 operator()() { return read(0); }
	u32 m_default = ~0u;
private:
	device_t *m_owner; item *m_items = nullptr; bool m_res = false;
	device_t *m_owner_cfg(); /* functions without an object belong to the device being configured */
	item *add(int kind); item *last();
	template <class C, typename F> static void bindf(mm_bind &b, device_t *base, const char *tag, F C::*f)
	{ mm_set(b, f); b.base = base; b.tag = tag; b.cast = &mm_cast<C>; }
};
using devcb_write_line = devcb; using devcb_write8 = devcb; using devcb_read8 = devcb; using devcb_read_line = devcb; using devcb_write16 = devcb; using devcb_read16 = devcb;
template <unsigned N> struct devcb_array { template <size_t... I> devcb_array(device_t &d, std::index_sequence<I...>) : m{((void)I, devcb(d))...} {} devcb_array(device_t &d) : devcb_array(d, std::make_index_sequence<N>()) {}
	devcb &operator[](unsigned i) { return m[i]; } void resolve_all() { for (devcb &c : m) c.resolve(); } void resolve_all_safe() { resolve_all(); } devcb m[N]; };

/* --- address maps ------------------------------------------------------------------ */
enum { AS_PROGRAM = 0, AS_DATA = 1, AS_IO = 2, AS_OPCODES = 3 };
class memory_view
{
public:
	memory_view(device_t &d, const char *tag) { (void)d; (void)tag; }
	void select(int n) { if (m_cur != n) { m_cur = n; update(); } }
	void disable() { select(-1); }
	int entry() const { return m_cur; }
	class sub { public: memory_view &v; int n; class address_map_entry &operator()(offs_t a, offs_t b); };
	sub operator[](int n) { return sub{*this, n}; }
	int m_cur = -1; address_map *m_map = nullptr; address_space *m_sp = nullptr; offs_t m_start = 0, m_end = 0;
	void update();
};
/* the bytes of a handler's data: what it returns, and its first parameter that is not the offset */
template <typename... A> struct mm_first { static const int v = 0; };
template <typename A, typename... B> struct mm_first<A, B...> { static const int v = is_ofs_<A>::value ? mm_first<B...>::v : int(sizeof(std::decay_t<A>)); };
template <> struct mm_first<> { static const int v = 0; };
template <typename F> struct mm_width { static const int r = 0, w = 0; };
template <typename R, typename... A> struct mm_width<R (A...)> { static const int r = std::is_void_v<R> ? 0 : int(sizeof(std::conditional_t<std::is_void_v<R>, int, R>)), w = mm_first<A...>::v; };
template <typename R, typename... A> struct mm_width<R (A...) const> : mm_width<R (A...)> {};
class address_map_entry
{
public:
	enum { M_NONE = 0, M_RAM, M_ROM, M_BANK, M_PORT, M_FN, M_NOP, M_UNMAP };
	offs_t m_start, m_end, m_mirror = 0, m_mask = ~0u, m_sel = 0; u32 m_umask = 0xffff; bool m_r8 = false, m_w8 = false, m_cs16 = false;
	address_map *m_owner; device_t *m_dev;
	u8 m_rk = M_NONE, m_wk = M_NONE; mm_fn m_rf, m_wf;
	const char *m_rtag = nullptr, *m_wtag = nullptr, *m_sharetag = nullptr, *m_region = nullptr; device_t *m_sharedev = nullptr;
	offs_t m_rofs = 0; u8 *m_mem = nullptr; memory_bank *m_rbank = nullptr, *m_wbank = nullptr; ioport_port *m_port = nullptr, *m_wport = nullptr;
	memory_view *m_view = nullptr; int m_viewn = 0;
	using E = address_map_entry;
	E &ram() { m_rk = m_wk = M_RAM; return *this; }
	E &rom() { m_rk = M_ROM; return *this; }
	E &readonly() { m_rk = M_RAM; return *this; }
	E &writeonly() { m_wk = M_RAM; return *this; }
	E &nopr() { m_rk = M_NOP; return *this; }
	E &nopw() { m_wk = M_NOP; return *this; }
	E &noprw() { m_rk = m_wk = M_NOP; return *this; }
	E &unmapr() { m_rk = M_UNMAP; return *this; }
	E &unmaprw() { m_rk = m_wk = M_UNMAP; return *this; }
	E &mirror(offs_t m) { m_mirror = m | m_sel; return *this; }
	E &mask(offs_t m) { m_mask = m; return *this; }
	E &select(offs_t m) { m_sel = m; m_mirror |= m; return *this; } /* lines that do not choose, but that the handler sees */
	E &umask16(u16 m) { m_umask = m; if (m_subb > m_suba) spread(); return *this; } u16 m_suba = 0, m_subb = 0; inline void spread(); E &cswidth(int w) { m_cs16 = w == 16; return *this; }
	E &region(const char *t, offs_t o) { m_region = t; m_rofs = o; return *this; }
	E &share(const char *t) { m_sharetag = t; m_sharedev = m_dev; return *this; }
	E &share(const finder_base &f) { m_sharetag = f.finder_tag(); m_sharedev = &f.finder_base_device(); return *this; }
	E &portr(const char *t) { m_rk = M_PORT; m_rtag = t; return *this; }
	E &portw(const char *t) { m_wk = M_PORT; m_wtag = t; return *this; }
	E &portrw(const char *t) { return portr(t), portw(t); }
	E &bankr(const char *t); E &bankw(const char *t); E &bankrw(const char *t) { return bankr(t), bankw(t); }
	E &bankr(const finder_base &f); E &bankw(const finder_base &f); E &bankrw(const finder_base &f) { return bankr(f), bankw(f); }
	E &view(memory_view &v);
	template <class C, typename F> E &r(F C::*f, const char *) { m_rk = M_FN; mm_set(m_rf, f); m_r8 = mm_width<F>::r == 1; m_rf.obj = mm_cast<C>(m_dev); return *this; }
	template <class C, typename F> E &w(F C::*f, const char *) { m_wk = M_FN; mm_set(m_wf, f); m_w8 = mm_width<F>::w == 1; m_wf.obj = mm_cast<C>(m_dev); return *this; }
	template <class C, typename F> E &r(const char *t, F C::*f, const char *) { m_rk = M_FN; mm_set(m_rf, f); m_r8 = mm_width<F>::r == 1; m_rf.obj = mm_cast<C>(find(t)); return *this; }
	template <class C, typename F> E &w(const char *t, F C::*f, const char *) { m_wk = M_FN; mm_set(m_wf, f); m_w8 = mm_width<F>::w == 1; m_wf.obj = mm_cast<C>(find(t)); return *this; }
	template <class U, bool R, class C, typename F> E &r(const device_finder<U, R> &d, F C::*f, const char *) { m_rk = M_FN; mm_set(m_rf, f); m_r8 = mm_width<F>::r == 1; m_rf.obj = static_cast<C *>(d.target()); return *this; }
	template <class U, bool R, class C, typename F> E &w(const device_finder<U, R> &d, F C::*f, const char *) { m_wk = M_FN; mm_set(m_wf, f); m_w8 = mm_width<F>::w == 1; m_wf.obj = static_cast<C *>(d.target()); return *this; }
	template <class C1, typename F1, class C2, typename F2> E &rw(F1 C1::*f, const char *n, F2 C2::*g, const char *o) { r(f, n); return w(g, o); }
	template <class D, class C1, typename F1, class C2, typename F2> E &rw(D &&d, F1 C1::*f, const char *n, F2 C2::*g, const char *o) { r(d, f, n); return w(d, g, o); }
	template <typename L> E &lr8(L &&l, const char *) { m_rk = M_FN; mm_set_functor(m_rf, std::forward<L>(l)); return *this; }
	template <typename L> E &lw8(L &&l, const char *) { m_wk = M_FN; mm_set_functor(m_wf, std::forward<L>(l)); return *this; }
	template <typename L> E &lr16(L &&l, const char *n) { return lr8(std::forward<L>(l), n); }
	template <typename L> E &lw16(L &&l, const char *n) { return lw8(std::forward<L>(l), n); }
	template <typename L, typename M> E &lrw8(L &&l, const char *n, M &&m, const char *o) { lr8(std::forward<L>(l), n); return lw8(std::forward<M>(m), o); }
	device_t *find(const char *tag);
	template <class C> E &m(const char *t, void (C::*f)(address_map &), const char *) { return sub(static_cast<C *>(find(t)), f); }
	template <class U, bool R, class C> E &m(const device_finder<U, R> &d, void (C::*f)(address_map &), const char *) { return sub(static_cast<C *>(d.target()), f); }
	template <class C> E &sub(C *d, void (C::*f)(address_map &));
};
class address_map
{
public:
	address_map(device_t &dev) : m_device(&dev) {}
	address_map_entry &operator()(offs_t a, offs_t b);
	void global_mask(offs_t m) { m_gmask = m; }
	void unmap_value_high() { m_unmap = 0xff; }
	void unmap_value_low() { m_unmap = 0; }
	device_t *m_device; offs_t m_gmask = ~0u; u8 m_unmap = 0;
	std::vector<address_map_entry *> m_e;
};
/* a device's own map, inside this entry */
template <class C> address_map_entry &address_map_entry::sub(C *d, void (C::*f)(address_map &))
{
	address_map_entry &self = *this; address_map *o = m_owner; const offs_t at = m_start, mir = m_mirror; const u32 um = m_umask; device_t *was = o->m_device; const size_t n = o->m_e.size(); o->m_device = d; (d->*f)(*o); o->m_device = was;
	for (size_t i = n; i < o->m_e.size(); i++) { o->m_e[i]->m_start += at; o->m_e[i]->m_end += at; o->m_e[i]->m_mirror |= mir; } (void)um; m_suba = u16(n); m_subb = u16(o->m_e.size()); return self;
}
/* an 8 bit map on one half of a 16 bit bus: every address counts twice */
inline void address_map_entry::spread()
{
	for (u32 i = m_suba; i < m_subb; i++) { address_map_entry &e = *m_owner->m_e[i]; e.m_start = m_start + 2 * (e.m_start - m_start); e.m_end = m_start + 2 * (e.m_end - m_start) + 1; e.m_umask = m_umask; } m_suba = m_subb = 0;
}
/* a space of 64 KB of bytes, as pages of 256 */
class address_space
{
public:
	address_space(cpu_device &cpu, address_map *map) : m_cpu(&cpu), m_map(map) {}
	static void *operator new(size_t n) { return mm_alloc(n, MM_HOT); }
	static void operator delete(void *) {}
	void compile(offs_t from = 0, offs_t to = 0xffff);
	u8 read_byte(offs_t a);
	void write_byte(offs_t a, u8 d);
	u16 read_word(offs_t a) { return u16(wide_r16(a, 0xffff)); } void write_word(offs_t a, u16 d) { wide_w16(a, d, 0xffff); } /* the 68000's */
	template <typename... H> void install_read_handler(offs_t a, offs_t b, H &&... h) { fix((*m_map)(a, b).r(std::forward<H>(h)...)); }
	template <typename... H> void install_write_handler(offs_t a, offs_t b, H &&... h) { fix((*m_map)(a, b).w(std::forward<H>(h)...)); }
	template <typename... H> void install_readwrite_handler(offs_t a, offs_t b, H &&... h) { fix((*m_map)(a, b).rw(std::forward<H>(h)...)); }
	template <typename... H> void install_write_mirror(offs_t a, offs_t b, offs_t mirror, H &&... h) { fix((*m_map)(a, b).mirror(mirror).w(std::forward<H>(h)...)); }
	void install_read_port(offs_t a, offs_t b, const char *t);
	void install_rom(offs_t a, offs_t b, void *p); void install_ram(offs_t a, offs_t b, void *p);
	template <typename... A> void unmap_read(A &&...) {} template <typename... A> void unmap_write(A &&...) {} template <typename... A> void unmap_readwrite(A &&...) {}
	u8 unmap() const { return 0; }
	void fix(address_map_entry &e);
	void prepare(address_map_entry &e);
	device_t &device() const;
	u8 slow_r(offs_t a); void slow_w(offs_t a, u8 d);
	cpu_device *m_cpu; address_map *m_map; int m_num = 0;
	const u8 **m_rd = nullptr; u8 **m_wr = nullptr; /* the CPU's page tables, or null (I/O) */
	u16 m_rl[256], m_wl[256];                       /* per page, a list in m_pool of entries to look at */
	std::vector<u16> m_pool;
	/* more than 64 KB (mm/wide.cpp): blocks of 64 KB of 32 pages, their lists in the same pool */
	struct mm_block_s **m_blk = nullptr; bool m_w16 = false, m_le = false; struct mm_block_s *m_none = nullptr, *m_spare = nullptr; address_map_entry *m_fall = nullptr; void clear_wide();
	void widen(struct mm_block_s **t, bool words, bool le = false); void compile_wide(offs_t from, offs_t to); address_map_entry *find_wide(offs_t a, bool w);
	u32 wide_r16(offs_t a, u32 mask); void wide_w16(offs_t a, u32 d, u32 mask); u8 wide_r8(offs_t a); void wide_w8(offs_t a, u8 d);
	template <typename T> void specific(T &t) { t.sp = this; } template <typename T> void cache(T &t) { t.sp = this; }
private:
	u16 list(const u16 *l, int n);
};

template <int A, int W, int S, endianness_t E> struct memory_access
{ struct specific { address_space *sp = nullptr; u8 read_byte(offs_t a) const { return sp->read_byte(a); } void write_byte(offs_t a, u8 d) const { sp->write_byte(a, d); } }; using cache = specific; };

/* --- the machine ----------------------------------------------------------------- */
class emu_timer
{
public:
	mm_fn m_fn; s64 m_due = INT64_MAX, m_period = INT64_MAX; s32 m_param = 0; u32 m_seq = 0; emu_timer *m_next = nullptr; bool m_on = true;
	void adjust(attotime start, s32 param = 0, attotime period = attotime::never);
	bool enable(bool e = true) { bool o = m_on; m_on = e; mm_retime(); return o; }
	void reset(attotime d = attotime::never) { adjust(d, m_param, attotime(m_period)); }
	attotime remaining() const; attotime elapsed() const;
	bool enabled() const { return m_on && m_due != INT64_MAX; }
	void set_param(s32 p) { m_param = p; }
	static void mm_retime();
	static void *operator new(size_t n) { return mm_alloc(n, MM_HOT); }
	static void operator delete(void *) {}
};
class timer_expired_delegate
{
public:
	timer_expired_delegate() {}
	template <class C> timer_expired_delegate(void (C::*f)(s32), const char *, C *o) { mm_set(fn, f); fn.obj = o; }
	mm_fn fn;
};
class device_scheduler
{
public:
	attotime time() const;
	void synchronize(timer_expired_delegate d = timer_expired_delegate(), s32 param = 0);
	template <typename... A> void boost_interleave(A &&...);
	void perfect_quantum(attotime d);
	void add_quantum(attotime q, attotime d); /* the CPUs take turns of q for a while */
};
struct bookkeeping_manager { void coin_counter_w(int, int) {} void coin_lockout_w(int, int) {} void coin_lockout_global_w(int) {} };
class tilemap_manager; class sound_manager { public: void system_mute(bool m); void system_enable(bool e) { system_mute(!e); } };
struct mm_output { mm_output &operator=(int) { return *this; } operator int() const { return 0; } };
template <int N = 1> struct output_finder { template <typename... A> output_finder(A &&...) {} void resolve() {} mm_output &operator[](int) { return o; } output_finder &operator=(int) { return *this; } mm_output o; };
struct output_manager { void set_value(const char *, int) {} };
class running_machine
{
public:
	device_scheduler &scheduler() { return m_sched; }
	bookkeeping_manager &bookkeeping() { return m_book; }
	tilemap_manager &tilemap() { return *m_tilemaps; }
	sound_manager &sound() { return m_sound; }
	output_manager &output() { return m_out; }
	const struct game_driver &system() const; struct save_ { template <typename... A> void register_postload(A &&...) {} template <typename... A> void register_presave(A &&...) {} }; save_ save() { return {}; }
	device_t &root_device() { return *m_root; }
	attotime time() const { return m_sched.time(); }
	bool side_effects_disabled() const { return false; }
	u32 rand() { return m_rand = m_rand * 1664525 + 1013904223; }
	const char *describe_context() const { return ""; }
	void schedule_soft_reset() { m_soft = true; } bool m_soft = false; struct nv { u8 *p; u32 n; } m_nv[4]; int m_nnv = 0; void add_nv(u8 *p, u32 n) { if (m_nnv < 4) m_nv[m_nnv++] = nv{p, n}; }
	template <class T> T *device(const char *t);
	device_t *m_devices = nullptr, *m_root = nullptr; memory_share *m_shares = nullptr; memory_bank *m_banks = nullptr;
	memory_region *m_regions = nullptr; ioport_port *m_ports = nullptr; emu_timer *m_timers = nullptr; cpu_device *m_cpus = nullptr;
	screen_device *m_screen = nullptr; tilemap_manager *m_tilemaps = nullptr;
	device_scheduler m_sched; bookkeeping_manager m_book; sound_manager m_sound; output_manager m_out; u32 m_rand = 0x9d14abd7;
	machine_config m_config;
	s64 m_frame_start = 0, m_slice_start = 0, m_slice_ps = 1, m_next_due = INT64_MAX; int m_lines = 262, m_slices = 262, m_mult = 1; struct pend { mm_fn fn; s32 param; } m_pend[8]; int m_npend = 0; u32 m_sliceid = 0; int m_slice = 0, m_boost = 0, m_qmult = 0; s64 m_quntil = 0;
	cpu_device *m_running = nullptr; bool m_mute = false;
};
extern running_machine *g_machine;
inline running_machine &device_t::machine() const { return *g_machine; }
template <class T> T *running_machine::device(const char *t) { return static_cast<T *>(m_root->subdevice(t)); }

template <class C> emu_timer *device_t::timer_alloc(void (C::*cb)(s32), const char *, void *)
{
	emu_timer *t = new emu_timer; mm_set(t->m_fn, cb); t->m_fn.obj = mm_cast<C>(this);
	t->m_next = g_machine->m_timers; g_machine->m_timers = t; return t;
}
template <class C> void device_t::set_addrmap(int space, void (C::*f)(address_map &))
{
	map_ref &m = m_map[space]; device_t *cur = g_machine->m_config.current_device();
	m.dev = cur; m.obj = mm_cast<C>(cur); memcpy(m.mf, (const void *)&f, sizeof f);
	m.call = [](void *o, void *const *mf, address_map &map) { void (C::*g)(address_map &); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(o)->*g)(map); };
}
inline emu_timer *device_t::timer_alloc(timer_expired_delegate d) { emu_timer *t = new emu_timer; t->m_fn = d.fn; t->m_next = g_machine->m_timers; g_machine->m_timers = t; return t; }
#define TIMER_CALLBACK_MEMBER(n) void n(s32 param)
#define TIMER_DEVICE_CALLBACK_MEMBER(n) void n(timer_device &timer, s32 param)
#define INTERRUPT_GEN_MEMBER(n) void n(device_t &device)
#define CUSTOM_INPUT_MEMBER(n) ioport_value n()
#define DECLARE_CUSTOM_INPUT_MEMBER(n) ioport_value n()
#define READ_LINE_MEMBER(n) int n()
#define IRQ_CALLBACK_MEMBER(n) int n(device_t &device, int irqline)
#define WRITE_LINE_MEMBER(n) void n(int state)
#define DECLARE_WRITE_LINE_MEMBER(n) void n(int state)

/* --- CPUs --------------------------------------------------------------------------- */
enum { CLEAR_LINE = 0, ASSERT_LINE, HOLD_LINE };
enum { INPUT_LINE_IRQ0 = 0, INPUT_LINE_IRQ1, INPUT_LINE_IRQ2, INPUT_LINE_IRQ3, INPUT_LINE_IRQ4, INPUT_LINE_IRQ5, INPUT_LINE_IRQ6, INPUT_LINE_IRQ7, INPUT_LINE_NMI = 32, INPUT_LINE_RESET = 64, INPUT_LINE_HALT = 65 };
enum { STATE_GENPC = -1, STATE_GENPCBASE = -2 };

enum { M6801_IS3_LINE = 40, M6801_IRQ1_LINE = 0 };
class cpu_device : public device_t
{
public:
	cpu_device(const machine_config &mc, device_type t, const char *tag, device_t *o, u32 clk) : device_t(mc, t, tag, o, clk) {}
	void set_input_line(int line, int state);
	void set_input_line_vector(int line, int v) { m_vector = v; }
	void set_input_line_and_vector(int line, int state, int v) { m_vector = v; m_vector_once = true; set_input_line(line, state); m_vector_once = false; }
	void pulse_input_line(int line, attotime) { if (line == M6801_IS3_LINE) { input(line, ASSERT_LINE); return; } set_input_line(line, ASSERT_LINE); m_pulse = line; if (line == INPUT_LINE_NMI) set_input_line(line, CLEAR_LINE); else if (line != INPUT_LINE_RESET) set_input_line(line, HOLD_LINE); else set_input_line(line, CLEAR_LINE); }
	template <class C> void set_vblank_int(const char *, void (C::*f)(device_t &), const char *) { setgen(m_vbl, f); }
	void remove_vblank_int() { m_vbl = gen(); }
	template <class C> void set_periodic_int(const char *, void (C::*f)(device_t &), const char *n, attotime p) { set_periodic_int(f, n, p); }
	template <class C> void set_periodic_int(void (C::*f)(device_t &), const char *, attotime p) { setgen(m_per, f); m_per_ps = p.ps; m_per_due = p.ps; }
	template <class C> void set_irq_acknowledge_callback(int (C::*f)(device_t &, int), const char *n) { set_irq_acknowledge_callback((const char *)nullptr, f, n); }
	template <class C> void set_irq_acknowledge_callback(const char *tag, int (C::*f)(device_t &, int), const char *)
	{
		m_ackb.base = g_machine->m_config.current_device(); m_ackb.tag = tag; m_ackb.cast = &mm_cast<C>; memcpy(m_ackb.mf, (const void *)&f, sizeof f); m_hasack = true;
		m_ackcall = [](void *o, void *const *mf, device_t &d) -> int { int (C::*h)(device_t &, int); memcpy((void *)&h, mf, sizeof h); return (static_cast<C *>(o)->*h)(d, 0); };
	}
	int irq_ack() { if (!m_ackb.obj) m_ackb.resolve(); return m_ackcall(m_ackb.obj, m_ackb.mf, *this); }
	mm_bind m_ackb; int (*m_ackcall)(void *, void *const *, device_t &) = nullptr; bool m_hasack = false;
	address_space &space(int n = AS_PROGRAM) const { return *m_space[n]; }
	cpu_device *as_cpu() override { return this; }
	virtual u32 pc() { return 0; } void set_disable() { m_off = true; } bool m_off = false; virtual u32 state_int(int) { return 0; }
	virtual u32 pcbase() { return pc(); }
	virtual void run(int cycles) = 0;                  /* the overshoot is the core's to carry */
	virtual void input(int line, int state) = 0;       /* not reset or halt */
	virtual int left() { return 0; }                    /* cycles left of the turn being run */
	virtual void eat(int) {}
	virtual u32 cpu_clock() const { return m_clock; }  /* cycles a second as run() counts them */
	virtual void bind_spaces() {}
	virtual u8 unmapped() const { return 0; }
	virtual bool bigend() const { return false; }
	u64 total_cycles() { return m_total + (m_turn - left()); }
	attotime cycles_to_attotime(u64 n) const { return attotime::from_ticks(n, cpu_clock()); } u64 attotime_to_cycles(attotime t) const { return t.as_ticks(cpu_clock()); }
	void adjust_icount(int n) { eat(-n); }
	virtual void space_changed(address_space *) {} /* its map has been compiled again */
	void yield() { eat(left()); } void spin() {} template <typename T> void spin_until_time(T) {}
	void suspend(int, int) { m_susp |= 4; if (m_turn) eat(left()); } void resume(int) { m_susp &= ~4; }
	bool suspended(int = 0) const { return m_susp != 0; }
	int input_state(int) const { return m_linestate; }
	void device_start() override; void clock_changed() override { retime(); }
	void retime();
	struct gen { void *obj = nullptr; void (*call)(void *, void *const *, device_t &) = nullptr; void *mf[2]; device_t *base = nullptr; void *(*cast)(device_t *) = nullptr; };
	template <class C> void setgen(gen &g, void (C::*f)(device_t &))
	{
		g.base = g_machine->m_config.current_device(); g.cast = &mm_cast<C>; memcpy(g.mf, (const void *)&f, sizeof f);
		g.call = [](void *o, void *const *mf, device_t &d) { void (C::*h)(device_t &); memcpy((void *)&h, mf, sizeof h); (static_cast<C *>(o)->*h)(d); };
	}
	void fire(gen &g) { if (g.call) g.call(g.cast(g.base), g.mf, *this); }
	address_space *m_space[4] = {}; int m_vector = 0xff; bool m_vector_once = false; int m_pulse = 0, m_linestate = 0;
	u32 m_susp = 0; u32 m_inc = 0, m_acc = 0; int m_turn = 0; u64 m_total = 0; gen m_vbl, m_per; s64 m_per_ps = 0, m_per_due = 0;
	/* lines that another CPU moves while this one still has its turn to come: at the same moment of it */
	struct later { int at, line, state; } m_lq[8]; static bool s_keep; /* see set_input_line() */ int m_nlq = 0; u32 m_sid = 0; void run_split(int n); void go(int upto, int k); int m_rem = 0;
	cpu_device *m_nextcpu = nullptr; bool m_idle = false; u32 m_ops = 0;
};
using device_execute_interface = cpu_device;
inline cpu_device &device_t::execute() { return *as_cpu(); }
enum { SUSPEND_REASON_HALT = 1, SUSPEND_REASON_RESET = 2, SUSPEND_ANY_REASON = ~0 };

/* --- game drivers ----------------------------------------------------------------------- */
class driver_device : public device_t
{
public:
	driver_device(const machine_config &mc, device_type t, const char *tag) : device_t(mc, t, "", nullptr, 0) {}
	virtual void driver_start() {}
	virtual void machine_start() {}
	virtual void machine_reset() {}
	virtual void sound_start() {}
	virtual void sound_reset() {}
	virtual void video_start() {}
	virtual void video_reset() {}
	void empty_init() {}
	void irq6_line_assert(device_t &d) { d.as_cpu()->set_input_line(6, ASSERT_LINE); } void irq0_line_hold(device_t &d) { d.execute().set_input_line(0, HOLD_LINE); }
	void irq0_line_assert(device_t &d) { d.execute().set_input_line(0, ASSERT_LINE); }
	void irq1_line_hold(device_t &d) { d.execute().set_input_line(1, HOLD_LINE); }
	void irq2_line_assert(device_t &d) { d.execute().set_input_line(2, ASSERT_LINE); }
	void irq3_line_assert(device_t &d) { d.execute().set_input_line(3, ASSERT_LINE); }
	void irq4_line_assert(device_t &d) { d.execute().set_input_line(4, ASSERT_LINE); }
	void irq5_line_assert(device_t &d) { d.execute().set_input_line(5, ASSERT_LINE); }
	void irq1_line_assert(device_t &d) { d.execute().set_input_line(1, ASSERT_LINE); }
	void irq2_line_hold(device_t &d) { d.execute().set_input_line(2, HOLD_LINE); }
	void irq5_line_hold(device_t &d) { d.execute().set_input_line(5, HOLD_LINE); }
	void irq7_line_hold(device_t &d) { d.execute().set_input_line(7, HOLD_LINE); }
	void irq3_line_hold(device_t &d) { d.execute().set_input_line(3, HOLD_LINE); }
	void irq4_line_hold(device_t &d) { d.execute().set_input_line(4, HOLD_LINE); }
	void irq6_line_hold(device_t &d) { d.execute().set_input_line(6, HOLD_LINE); }
	void nmi_line_pulse(device_t &d) { d.execute().set_input_line(INPUT_LINE_NMI, ASSERT_LINE); d.execute().set_input_line(INPUT_LINE_NMI, CLEAR_LINE); }
	void nmi_line_assert(device_t &d) { d.execute().set_input_line(INPUT_LINE_NMI, ASSERT_LINE); }
	void flip_screen_set(u32 on) { u8 v = on ? 0xff : 0; if (v != m_flip_screen_x) { m_flip_screen_x = m_flip_screen_y = v; updateflip(); } }
	void flip_screen_x_set(u32 on) { m_flip_screen_x = on ? 0xff : 0; updateflip(); }
	void flip_screen_y_set(u32 on) { m_flip_screen_y = on ? 0xff : 0; updateflip(); }
	u32 flip_screen() const { return m_flip_screen_x; }
	u32 flip_screen_x() const { return m_flip_screen_x; }
	u32 flip_screen_y() const { return m_flip_screen_y; }
	void updateflip();
	/* MCFG_*_OVERRIDE */
	struct ovr { void *mf[2]; void (*call)(driver_device *, void *const *) = nullptr; } m_ovr[4];
	template <class C> void set_override(int k, void (C::*f)())
	{ memcpy(m_ovr[k].mf, (const void *)&f, sizeof f); m_ovr[k].call = [](driver_device *d, void *const *mf) { void (C::*g)(); memcpy((void *)&g, mf, sizeof g); (static_cast<C *>(d)->*g)(); }; }
	void phase(int k); /* 0 machine_start, 1 video_start, 2 machine_reset, 3 video_reset */
	u8 m_flip_screen_x = 0, m_flip_screen_y = 0;
};
#define DECLARE_MACHINE_START(n) void machine_start_##n()
#define DECLARE_MACHINE_RESET(n) void machine_reset_##n()
#define MACHINE_RESET_CALL_MEMBER(n) machine_reset_##n()
#define VIDEO_START_CALL_MEMBER(n) video_start_##n()
#define MACHINE_START_CALL_MEMBER(n) machine_start_##n()
#define DECLARE_VIDEO_START(n) void video_start_##n()
#define MACHINE_START_MEMBER(c, n) void c::machine_start_##n()
#define MACHINE_RESET_MEMBER(c, n) void c::machine_reset_##n()
#define VIDEO_START_MEMBER(c, n) void c::video_start_##n()
#define MCFG_MACHINE_START_OVERRIDE(c, n) static_cast<driver_device *>(config.m_root)->set_override(0, &c::machine_start_##n);
#define MCFG_MACHINE_RESET_OVERRIDE(c, n) static_cast<driver_device *>(config.m_root)->set_override(2, &c::machine_reset_##n);
#define MCFG_VIDEO_START_OVERRIDE(c, n) static_cast<driver_device *>(config.m_root)->set_override(1, &c::video_start_##n);

struct rom_entry { const char *name; const char *hash; u32 ofs, len, flags; };
enum : u32 { ROME_REGION = 1, ROME_FILE, ROME_CONT, ROME_RELOAD, ROME_FILL, ROME_COPY, ROME_IGNORE, ROME_END = 0 };
#define ROM_F(kind, flags) (u32(kind) | (flags))
#define ROM_SKIP(n) (u32(n) << 4)       /* bytes left out after each group */
#define ROM_GROUPWORD (1u << 8)         /* groups of two bytes */
#define ROM_GROUPDWORD (3u << 8)
#define ROM_REVERSE (1u << 10)
#define ROM_GROUPSIZE(n) ((n) == 16 ? 1u << 21 : ((n) - 1u) << 8)
#define ROM_NIBBLE_LO (1u << 11)
#define ROM_NIBBLE_HI (1u << 12)
#define ROM_BIOS(n) ((n) ? 1u << 22 : 0u)   /* only the first choice is kept */
#define ROMREGION_16BIT (1u << 16)
#define ROMREGION_LE (0u)
#define ROMREGION_BE (1u << 17)
#define ROMREGION_INVERT (1u << 18)
#define ROMREGION_ERASEFF (1u << 19)
#define ROMREGION_ERASE00 (0u)
#define ROMREGION_ERASEVAL(x) (0u)
#define ROM_START(n) static const rom_entry rom_##n[] = {
#define ROM_END {nullptr, nullptr, 0, 0, ROME_END} };
#define ROM_REGION(len, tag, fl) {tag, nullptr, 0, u32(len), ROM_F(ROME_REGION, u32(fl))},
#define ROM_REGION16_BE(len, tag, fl) ROM_REGION(len, tag, (fl) | ROMREGION_16BIT | ROMREGION_BE)
#define ROM_REGION16_LE(len, tag, fl) ROM_REGION(len, tag, (fl) | ROMREGION_16BIT)
#define ROMX_LOAD(n, o, l, h, fl) {n, h, u32(o), u32(l), ROM_F(ROME_FILE, u32(fl))},
#define ROM_LOAD(n, o, l, h) ROMX_LOAD(n, o, l, h, 0)
#define ROM_LOAD_OPTIONAL(n, o, l, h) ROMX_LOAD(n, o, l, h, 0)
#define ROM_LOAD_IF(n, o, l, h) ROMX_LOAD(n, o, l, h, 1u << 23) /* the game goes on without it */
#define ROM_LOAD16_BYTE(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_SKIP(1))
#define ROM_LOAD16_WORD(n, o, l, h) ROMX_LOAD(n, o, l, h, 0)
#define ROM_LOAD16_WORD_SWAP(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_GROUPWORD | ROM_REVERSE)
#define ROM_LOAD32_WORD(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_GROUPWORD | ROM_SKIP(2))
#define ROM_LOAD32_WORD_SWAP(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_GROUPWORD | ROM_REVERSE | ROM_SKIP(2))
#define ROM_LOAD64_WORD_SWAP(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_GROUPWORD | ROM_REVERSE | ROM_SKIP(6))
#define ROM_LOAD64_WORD(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_GROUPWORD | ROM_SKIP(6))
#define ROM_LOAD64_BYTE(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_SKIP(7))
#define ROM_LOAD32_BYTE(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_SKIP(3))
#define ROM_LOAD_NIB_HIGH(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_NIBBLE_HI)
#define ROM_LOAD_NIB_LOW(n, o, l, h) ROMX_LOAD(n, o, l, h, ROM_NIBBLE_LO)
#define ROM_CONTINUE(o, l) {nullptr, nullptr, u32(o), u32(l), ROME_CONT},
#define ROM_IGNORE(l) {nullptr, nullptr, 0, u32(l), ROME_IGNORE},
#define ROM_RELOAD(o, l) {nullptr, nullptr, u32(o), u32(l), ROME_RELOAD},
#define ROM_RELOAD_PLAIN(o, l) {nullptr, nullptr, u32(o), u32(l), ROME_RELOAD | (1u << 20)},
#define ROM_FILL(o, l, v) {nullptr, nullptr, u32(o), u32(l), ROM_F(ROME_FILL, u32(u8(v)) << 24)},
#define ROM_COPY(tag, so, o, l) {tag, nullptr, u32(o), u32(l), ROME_COPY}, {nullptr, nullptr, u32(so), 0, 0xf},
#define ROM_SYSTEM_BIOS(...)
#define ROM_DEFAULT_BIOS(...)
#define CRC(x) "R" #x
#define SHA1(x) ""
#define BAD_DUMP ""
#define NO_DUMP "!"
#define rom_name_(n) rom_##n

struct input_builder;
struct game_driver
{
	const char *name, *parent, *year, *manufacturer, *title;
	const rom_entry *rom;
	void (*ports)(input_builder &);
	driver_device *(*create)(const machine_config &);
	void (*config)(driver_device *, machine_config &);
	void (*init)(driver_device *);
	u16 orient; u32 flags;
};
enum { ORIENTATION_FLIP_X = 1, ORIENTATION_FLIP_Y = 2, ORIENTATION_SWAP_XY = 4 };
enum { ROT0 = 0, ROT90 = 4 | 1, ROT180 = 3, ROT270 = 4 | 2 };
enum : u32 { MACHINE_SUPPORTS_SAVE = 1, MACHINE_NOT_WORKING = 2, MACHINE_NO_SOUND = 4, MACHINE_IMPERFECT_SOUND = 8, MACHINE_IMPERFECT_GRAPHICS = 16, MACHINE_IMPERFECT_COLORS = 32,
	MACHINE_NO_COCKTAIL = 64, MACHINE_UNEMULATED_PROTECTION = 128, MACHINE_WRONG_COLORS = 256, MACHINE_IS_INCOMPLETE = 512, MACHINE_NODEVICE_LAN = 0, MACHINE_NO_SOUND_HW = 0, MACHINE_IMPERFECT_CONTROLS = 0, MACHINE_IMPERFECT_TIMING = 0, MACHINE_NODEVICE_MICROPHONE = 0, MACHINE_REQUIRES_ARTWORK = 0, MACHINE_NODEVICE_PRINTER = 0 };
#define GAME(YEAR, N, PARENT, MACH, INPUT, CLASS, INIT, MON, CO, TITLE, FLAGS) \
	extern const game_driver driver_##N; \
	const game_driver driver_##N = { #N, #PARENT, #YEAR, CO, TITLE, rom_##N, &construct_ioport_##INPUT, \
		[](const machine_config &mc) -> driver_device * { static constexpr device_type_impl ty{#N}; return new CLASS(mc, ty, #N); }, \
		[](driver_device *d, machine_config &c) { static_cast<CLASS *>(d)->MACH(c); }, \
		[](driver_device *d) { static_cast<CLASS *>(d)->INIT(); }, u16(MON), u32(FLAGS) };
#define GAMEL(YEAR, N, PARENT, MACH, INPUT, CLASS, INIT, MON, CO, TITLE, FLAGS, L) GAME(YEAR, N, PARENT, MACH, INPUT, CLASS, INIT, MON, CO, TITLE, FLAGS)

template <class C, typename R> void input_builder::custom(const char *tag, R (C::*m)(), const char *) { mm_set(f->fn, m); f->fn.obj = mm_cast<C>(dev->subdevice(tag)); port->m_dynamic = true; }
template <class C, typename R> void input_builder::custom(const char *tag, R (C::*m)() const, const char *) { mm_set(f->fn, m); f->fn.obj = mm_cast<C>(dev->subdevice(tag)); port->m_dynamic = true; }
template <class C, typename R> void input_builder::output(const char *tag, R (C::*m)(int)) { mm_set(f->wfn, m); f->wfn.obj = mm_cast<C>(dev->subdevice(tag)); }
inline void finder_base::set_tag(const char *t) { m_tag = t; if (device_t *d = g_machine ? g_machine->m_config.current_device() : nullptr) m_base = d; }
template <class T, bool Req> void device_finder<T, Req>::findit()
{
	if (!m_p) if (device_t *d = m_base->subdevice(m_tag)) m_p = static_cast<T *>(d);
	if (Req && !m_p) mm_fatal("device not found", m_tag);
}
template <bool Req> void bank_finder<Req>::findit() { m_p = m_base->membank(m_tag, Req); if (Req && !m_p) mm_fatal("bank not found", m_tag); }
template <bool Req> void region_finder<Req>::findit() { m_p = m_base->memregion(m_tag); if (Req && !m_p) mm_fatal("region not found", m_tag); }
template <class T, bool Req> void region_ptr_finder<T, Req>::findit()
{ memory_region *r = m_base->memregion(m_tag); if (r) { m_p = reinterpret_cast<T *>(r->base()); m_n = r->bytes() / sizeof(T); } else if (Req) mm_fatal("region not found", m_tag); }
template <class T, bool Req> void share_finder<T, Req>::findit()
{ memory_share *s = m_base->memshare(m_tag); if (s) { m_p = static_cast<T *>(s->ptr()); m_n = s->bytes(); } else if (Req) mm_fatal("share not found", m_tag); }
template <bool Req> void ioport_finder<Req>::findit() { m_p = m_base->ioport(m_tag); if (Req && !m_p) mm_fatal("port not found", m_tag); }
memory_share *mm_new_share(device_t *owner, const char *tag, size_t bytes);
template <class T> memory_share_creator<T>::memory_share_creator(device_t &base, const char *tag, size_t bytes, endianness_t e) : share_finder<T, true>(base, tag)
{ mm_new_share(&base, tag, bytes)->m_bigend = e == ENDIANNESS_BIG; }

template <typename S> class device_delegate;
template <typename R, typename... A> class device_delegate<R (A...)>
{
public:
	device_delegate(device_t &d) : m_owner(&d) {} template <class C> device_delegate(device_t &d, R (C::*f)(A...), const char *) : m_owner(&d) { bindto(&d, nullptr, f); }
	template <class C> void set(R (C::*f)(A...), const char *) { bindto(g_machine->m_config.current_device(), nullptr, f); }
	template <class U, bool Q, class C> void set(const device_finder<U, Q> &d, R (C::*f)(A...), const char *) { bindto(&d.finder_base_device(), d.finder_tag(), f); }
	template <class C> void set(const char *tag, R (C::*f)(A...), const char *) { bindto(g_machine->m_config.current_device(), tag, f); }
	template <class C> void bindto(device_t *b, const char *tag, R (C::*f)(A...))
	{ m_base = b; m_tag = tag; m_cast = &mm_cast<C>; memcpy(m_mf, (const void *)&f, sizeof f); m_call = [](void *o, void *const *mf, A... a) -> R { R (C::*g)(A...); memcpy((void *)&g, mf, sizeof g); return (static_cast<C *>(o)->*g)(a...); }; }
	void resolve() { if (m_call) m_obj = m_cast(m_tag ? m_base->subdevice(m_tag) : m_base); } void resolve_safe(int = 0) { resolve(); }
	bool isnull() const { return !m_call; }
	template <class C, class D> void set(D &d, R (C::*f)(A...), const char *) { bindto(&d, nullptr, f); }
	R operator()(A... a) const { if (!m_obj) const_cast<device_delegate *>(this)->resolve(); return m_call(m_obj, m_mf, a...); }
private:
	device_t *m_owner, *m_base = nullptr; const char *m_tag = nullptr; void *(*m_cast)(device_t *) = nullptr; void *m_mf[2]; R (*m_call)(void *, void *const *, A...) = nullptr; void *m_obj = nullptr;
};
template <typename S> class smo_delegate : public device_delegate<S>
{
public:
	using device_delegate<S>::device_delegate;
	template <unsigned N> struct array { template <size_t... I> array(device_t &d, std::index_sequence<I...>) : m{((void)I, smo_delegate(d))...} {} array(device_t &d) : array(d, std::make_index_sequence<N>()) {} smo_delegate &operator[](unsigned i) { return m[i]; } smo_delegate m[N]; };
};
using read8smo_delegate = smo_delegate<u8 ()>; using write8smo_delegate = smo_delegate<void (u8)>;
struct device_mixer_interface { template <typename... A> device_mixer_interface(A &&...) {} };
#include "mmvideo.h"
#include "mmdevs.h"
#include "more.h"
#include "more2.h"

/* everything an unchanged #include line may ask for */
#endif

#define NATIVE_ENDIAN_VALUE_LE_BE(l, b) (l)

#ifndef ROMREGION_ERASE
#define ROMREGION_ERASE ROMREGION_ERASE00
#endif
