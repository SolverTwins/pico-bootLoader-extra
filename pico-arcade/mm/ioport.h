/* MAME's input ports: lists built when a game starts, read from the pads. */
enum ioport_type : u8 { IPT_UNUSED = 0, IPT_UNKNOWN, IPT_CUSTOM, IPT_DIP, IPT_CONF, IPT_VBLANK_, IPT_OUTPUT,
	IPT_START1, IPT_START2, IPT_START3, IPT_START4, IPT_START5, IPT_START6, IPT_START7, IPT_START8, IPT_COIN1, IPT_COIN2, IPT_COIN3, IPT_COIN4, IPT_SERVICE1, IPT_SERVICE2, IPT_SERVICE3, IPT_SERVICE4, IPT_SERVICE, IPT_TILT, IPT_START, IPT_COIN,
	IPT_JOYSTICK_UP, IPT_JOYSTICK_DOWN, IPT_JOYSTICK_LEFT, IPT_JOYSTICK_RIGHT,
	IPT_JOYSTICKLEFT_UP, IPT_JOYSTICKLEFT_DOWN, IPT_JOYSTICKLEFT_LEFT, IPT_JOYSTICKLEFT_RIGHT,
	IPT_JOYSTICKRIGHT_UP, IPT_JOYSTICKRIGHT_DOWN, IPT_JOYSTICKRIGHT_LEFT, IPT_JOYSTICKRIGHT_RIGHT,
	IPT_BUTTON1, IPT_BUTTON2, IPT_BUTTON3, IPT_BUTTON4, IPT_BUTTON5, IPT_BUTTON6, IPT_BUTTON7, IPT_BUTTON8, IPT_BUTTON9, IPT_BUTTON10,
	IPT_POSITIONAL, IPT_DIAL, IPT_DIAL_V, IPT_PADDLE, IPT_PEDAL, IPT_PEDAL1 = IPT_PEDAL, IPT_PEDAL2, IPT_TRACKBALL_X, IPT_TRACKBALL_Y, IPT_LIGHTGUN_X, IPT_LIGHTGUN_Y, IPT_AD_STICK_X, IPT_AD_STICK_Y,
	IPT_MEMORY_RESET, IPT_KEYBOARD, IPT_OTHER, IPT_MAHJONG_A, IPT_MAHJONG_B, IPT_MAHJONG_C, IPT_MAHJONG_D, IPT_MAHJONG_E, IPT_MAHJONG_F, IPT_MAHJONG_G, IPT_MAHJONG_H, IPT_MAHJONG_I,
	IPT_MAHJONG_J, IPT_MAHJONG_K, IPT_MAHJONG_L, IPT_MAHJONG_M, IPT_MAHJONG_N, IPT_MAHJONG_KAN, IPT_MAHJONG_PON, IPT_MAHJONG_CHI, IPT_MAHJONG_REACH, IPT_MAHJONG_RON, IPT_MAHJONG_FLIP_FLOP,
	IPT_MAHJONG_LAST_CHANCE, IPT_MAHJONG_BET, IPT_POKER_HOLD1, IPT_POKER_HOLD2, IPT_POKER_HOLD3, IPT_POKER_HOLD4, IPT_POKER_HOLD5, IPT_GAMBLE_DEAL, IPT_GAMBLE_BET, IPT_GAMBLE_KEYIN, IPT_GAMBLE_KEYOUT, IPT_GAMBLE_BOOK, IPT_GAMBLE_DOOR };
enum : u32 { IP_ACTIVE_HIGH = 0, IP_ACTIVE_LOW = 0xffffffffu };
struct ioport_setting { const char *name; u32 value; ioport_setting *next; const char *condtag; u32 condmask, condval; u8 condop; };
struct ioport_field
{
	u32 mask = 0, def = 0, value = 0; u8 type = 0, player = 0, impulse = 0, way = 8; bool cocktail = false, toggle = false, on = true; u8 count = 0;
	const char *name = nullptr; const char *condtag = nullptr; u32 condmask = 0, condval = 0; u8 condop = 0; bool sensrev = false;
	ioport_setting *settings = nullptr; mm_fn fn, wfn; ioport_port *port = nullptr; ioport_field *next = nullptr;
	u16 delta = 0; u32 pos = 0; s32 amin = 0, amax = 0; bool minmax = false; bool wasdown = false; const u32 *remap = nullptr; s8 fup = 0, fdir = 0; bool manual = false;
	/* PORT_CHANGED_MEMBER */
	void (*chg)(void *, void *const *, ioport_field &, u32, u32, u32) = nullptr; void *cmf[2]; device_t *cbase = nullptr; const char *ctag = nullptr; void *(*ccast)(device_t *) = nullptr; u32 cparam = 0, clast = 0;
};
class ioport_port
{
public:
	const char *m_tag = nullptr; device_t *m_dev = nullptr; ioport_field *m_fields = nullptr; ioport_port *m_next = nullptr; u32 m_static = 0; bool m_dynamic = false;
	u32 read(); u32 live_(){ return read(); }
	void write(u32 d, u32 mask = ~0u) { for (ioport_field *f = m_fields; f; f = f->next) if (f->wfn && (f->mask & mask)) f->wfn(0, (((f->def ? ~d : d) & f->mask) >> __builtin_ctz(f->mask)), ~0u); }
	void update(u32 pads); /* once a frame */
};
struct input_builder
{
	device_t *dev; ioport_port *port = nullptr; ioport_field *f = nullptr; ioport_setting *s = nullptr;
	void start(const char *tag); void modify(const char *tag);
	input_builder &bit(u32 mask, u32 def, int type); input_builder &dip(u32 mask, u32 def, const char *name, int type = IPT_DIP);
	void setting(u32 v, const char *name);
	void condition(const char *t, u32 m, u8 op, u32 v) { if (s) { s->condtag = t; s->condmask = m; s->condop = op; s->condval = v; } else { f->condtag = t; f->condmask = m; f->condop = op; f->condval = v; } } /* of a switch's value, or of the whole field */
	template <class C, typename R> void custom(R (C::*m)(), const char *) { mm_set(f->fn, m); f->fn.obj = mm_cast<C>(dev); port->m_dynamic = true; }
	template <class C, typename R> void custom(const char *tag, R (C::*m)(), const char *);
	template <class C, typename R> void custom(const char *tag, R (C::*m)() const, const char *);
	template <class C, typename R> void output(const char *tag, R (C::*m)(int));
	void setwritten() {}
	template <class C> void changed(const char *tag, void (C::*m)(ioport_field &, u32, u32, u32), u32 p)
	{
		f->cbase = dev; f->ctag = tag && *tag ? tag : nullptr; f->ccast = &mm_cast<C>; memcpy(f->cmf, (const void *)&m, sizeof m); f->cparam = p; f->clast = ~0u;
		f->chg = [](void *o, void *const *mf, ioport_field &g, u32 a, u32 b, u32 c) { void (C::*h)(ioport_field &, u32, u32, u32); memcpy((void *)&h, mf, sizeof h); (static_cast<C *>(o)->*h)(g, a, b, c); };
	}
};
#define INPUT_PORTS_START(n) __attribute__((unused)) void construct_ioport_##n(input_builder &ib) {
#define INPUT_PORTS_END }
#define INPUT_PORTS_NAME(n) construct_ioport_##n
#define INPUT_PORTS_EXTERN(n) void construct_ioport_##n(input_builder &)
#define PORT_INCLUDE(n) construct_ioport_##n(ib);
#define PORT_START(t) ib.start(t);
#define PORT_MODIFY(t) ib.modify(t);
#define PORT_BIT(m, d, t) ib.bit(m, (d) == IP_ACTIVE_LOW ? (m) : (d), t);
#define PORT_DIPNAME(m, d, n) ib.dip(m, d, n);
#define PORT_CONFNAME(m, d, n) ib.dip(m, d, n, IPT_CONF);
#define PORT_DIPSETTING(v, n) ib.setting(v, n);
#define PORT_CONFSETTING(v, n) ib.setting(v, n);
#define PORT_DIPLOCATION(x)
#define PORT_DIPUNKNOWN_DIPLOC(m, d, l) PORT_DIPNAME(m, d, nullptr) PORT_DIPSETTING((m) & (d), "Off") PORT_DIPSETTING((m) & ~(d), "On")
#define PORT_DIPUNUSED_DIPLOC(m, d, l) PORT_DIPUNKNOWN_DIPLOC(m, d, l)
#define PORT_DIPUNKNOWN(m, d) PORT_DIPUNKNOWN_DIPLOC(m, d, 0)
#define PORT_DIPUNUSED(m, d) PORT_DIPUNKNOWN_DIPLOC(m, d, 0)
#define PORT_SERVICE(m, d) PORT_DIPNAME(m, (m) & (d), "Service Mode") PORT_DIPSETTING((m) & (d), "Off") PORT_DIPSETTING((m) & ~(d), "On")
#define PORT_SERVICE_DIPLOC(m, d, l) PORT_SERVICE(m, d)
#define PORT_SERVICE_NO_TOGGLE(m, d) PORT_BIT(m, (m) & (d), IPT_UNUSED)
#define PORT_OPTIONAL
#define PORT_PLAYER(n) ib.f->player = (n) - 1;
#define PORT_COCKTAIL ib.f->player = 1; ib.f->cocktail = true;
#define PORT_8WAY ib.f->way = 8;
#define PORT_4WAY ib.f->way = 4;
#define PORT_2WAY ib.f->way = 2;
#define PORT_NAME(x)
#define PORT_CODE(x)
#define PORT_CODE_INC(x)
#define PORT_CODE_DEC(x)
#define PORT_TOGGLE ib.f->toggle = true;
#define PORT_CROSSHAIR(...)
#define PORT_REMAP_TABLE(x) ib.f->remap = x;
/* a rotary joystick turns by itself to where the pad points: the position for up, and whether they go clockwise */
#define PORT_FOLLOW(up, dir) ib.f->fup = up; ib.f->fdir = dir;
#define PORT_IMPULSE(n) ib.f->impulse = n;
#define PORT_CONDITION(t, m, op, v) ib.condition(t, m, op, v);
enum { EQUALS = 0, NOTEQUALS };
#define PORT_CUSTOM_MEMBER(...) ib.custom(__VA_ARGS__);
#define PORT_READ_LINE_MEMBER(...) ib.custom(__VA_ARGS__);
#define PORT_READ_LINE_DEVICE_MEMBER(t, C, m) ib.custom(t, &C::m, "");
#define PORT_WRITE_LINE_DEVICE_MEMBER(t, C, m) ib.output(t, &C::m);
#define PORT_CUSTOM_DEVICE_MEMBER(...) ib.custom(__VA_ARGS__);
#define PORT_VBLANK(s) ib.f->type = IPT_VBLANK_; ib.port->m_dynamic = true;
#define PORT_SENSITIVITY(n)
#define PORT_KEYDELTA(n) ib.f->delta = n;
#define PORT_MINMAX(a, b) ib.f->amin = a; ib.f->amax = b; ib.f->minmax = true;
#define PORT_REVERSE ib.f->sensrev = true;
#define PORT_RESET
#define PORT_WRAPS
#define PORT_POSITIONS(n) ib.f->count = n;
#define PORT_FULL_TURN_COUNT(n)
#define PORT_CENTERDELTA(n)
#define PORT_CHANGED_MEMBER(d, C, m, p) ib.changed(d, &C::m, p);
#define INPUT_CHANGED_MEMBER(n) void n(ioport_field &field, u32 param, u32 oldval, u32 newval)
#define DECLARE_INPUT_CHANGED_MEMBER(n) void n(ioport_field &field, u32 param, u32 oldval, u32 newval)
#define PORT_WRITE_LINE_MEMBER(...)
#define DEF_STR(x) mmstr_##x
#define S_(a, b) static constexpr const char *mmstr_##a = b;
S_(Off,"Off") S_(On,"On") S_(No,"No") S_(Yes,"Yes") S_(Lives,"Lives") S_(Bonus_Life,"Bonus Life") S_(Difficulty,"Difficulty") S_(Demo_Sounds,"Demo Sounds") S_(Coinage,"Coinage")
S_(Coin_A,"Coin A") S_(Coin_B,"Coin B") S_(9C_1C,"9 Coins/1") S_(8C_1C,"8 Coins/1") S_(7C_1C,"7 Coins/1") S_(6C_1C,"6 Coins/1") S_(5C_1C,"5 Coins/1") S_(4C_1C,"4 Coins/1") S_(3C_1C,"3 Coins/1") S_(8C_3C,"8 Coins/3") S_(4C_2C,"4 Coins/2") S_(5C_2C,"5 Coins/2")
S_(2C_1C,"2 Coins/1") S_(5C_3C,"5 Coins/3") S_(3C_2C,"3 Coins/2") S_(4C_3C,"4 Coins/3") S_(4C_4C,"4 Coins/4") S_(3C_3C,"3 Coins/3") S_(2C_2C,"2 Coins/2") S_(1C_1C,"1 Coin/1") S_(4C_5C,"4 Coins/5") S_(3C_4C,"3 Coins/4") S_(2C_3C,"2 Coins/3") S_(4C_7C,"4 Coins/7") S_(3C_5C,"3 Coins/5") S_(2C_4C,"2 Coins/4") S_(1C_2C,"1 Coin/2") S_(2C_5C,"2 Coins/5") S_(2C_6C,"2 Coins/6") S_(1C_3C,"1 Coin/3") S_(2C_7C,"2 Coins/7") S_(2C_8C,"2 Coins/8") S_(1C_4C,"1 Coin/4") S_(1C_5C,"1 Coin/5") S_(1C_6C,"1 Coin/6") S_(1C_7C,"1 Coin/7") S_(1C_8C,"1 Coin/8") S_(1C_9C,"1 Coin/9")
S_(Medium_Easy,"Medium Easy") S_(Southeast_Asia,"Southeast Asia") S_(Trackball,"Trackball") S_(Controller,"Controller") S_(Korea,"Korea") S_(Hong_Kong,"Hong Kong") S_(Taiwan,"Taiwan") S_(Asia,"Asia") S_(Chinese,"Chinese") S_(Italian,"Italian") S_(German,"German") S_(French,"French") S_(Spanish,"Spanish") S_(Table,"Table") S_(Special,"Special") S_(Korean,"Korean") S_(Medium_Difficult,"Medium Difficult") S_(Free_Play,"Free Play") S_(Continue_Price,"Continue Price") S_(Europe,"Europe") S_(USA,"USA") S_(Joystick,"Joystick") S_(Version,"Version") S_(World,"World") S_(Japan,"Japan") S_(Cabinet,"Cabinet") S_(Upright,"Upright") S_(Cocktail,"Cocktail") S_(Flip_Screen,"Flip Screen") S_(Service_Mode,"Service Mode") S_(Unused,"Unused") S_(Unknown,"Unknown") S_(Normal,"Normal") S_(Hard,"Hard") S_(Harder,"Harder") S_(Hardest,"Hardest") S_(Easy,"Easy") S_(Easier,"Easier") S_(Easiest,"Easiest") S_(Medium,"Medium") S_(Difficult,"Difficult") S_(Very_Difficult,"Very Difficult") S_(Very_Hard,"Very Hard") S_(Very_Easy,"Very Easy") S_(High,"High") S_(Low,"Low") S_(Very_High,"Very High") S_(Very_Low,"Very Low") S_(None,"None") S_(Infinite,"Infinite") S_(Allow_Continue,"Allow Continue") S_(Continues,"Continues") S_(Controls,"Controls") S_(Dual,"Dual") S_(Single,"Single") S_(English,"English") S_(Japanese,"Japanese") S_(Language,"Language") S_(Level_Select,"Level Select") S_(Mono,"Mono") S_(Stereo,"Stereo") S_(Test,"Test") S_(Players,"Players") S_(Game_Time,"Game Time") S_(Region,"Region") S_(Alternate,"Alternate") S_(Higher, "Higher") S_(Highest,"Highest") S_(Lowest,"Lowest") S_(Medium_Hard,"Medium Hard") S_(Hardest_,"") S_(Reverse,"Reverse") S_(Standard,"Standard")
#undef S_
