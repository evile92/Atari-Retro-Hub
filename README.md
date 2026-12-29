# Atari Retro Hub

مشغّل شخصي (PWA) لألعاب **NES / Famicom** و **Atari 2600** بواجهة عربية وإنجليزية (`RTL` / `LTR`) ودعم يد التحكم (**PS4 DualShock 4 / Xbox / USB / Bluetooth**) وأزرار اللمس على الهاتف.

> **ملاحظة مهمة (Zero ROMs):** لا يحتوي هذا المستودع أو التطبيق المنشور على أي ملفات ألعاب (`ROMs`). جميع الملفات التي تضيفها بصيغة `.nes` أو `.a26` أو `.bin` أو `.zip` تُحفظ محلياً داخل متصفح جهازك عبر **`IndexedDB`** فقط ولا تُرفع لأي خادم خارجي.

## Features / المزايا
- **100% ROM-free & Private:** Import single ROMs or a `.zip` archive containing multiple games; everything stays locally in `IndexedDB`.
- **Direct Gamepad Bridge:** Works seamlessly with PS4 DualShock 4, Xbox, and standard controllers on both menus (`Share / L2 = Select`, `Options / R2 = Start`) and gameplay (D-Pad + Left Analog Stick).
- **Bilingual UI:** Instant toggle between Arabic (`RTL`) and English (`LTR`), plus Dark Atari and Light Famicom themes.
- **PWA Ready:** Installable on desktop and mobile with offline caching via Service Worker.

## Local Development / التشغيل محلياً
```bash
npm install
npm run dev
```

## Build / البناء
```bash
npm run build
```
