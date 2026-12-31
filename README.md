<div align="center">
  <img src="public/logo.png" alt="Atari Retro Hub" width="140" />
  <h1>Atari Retro Hub</h1>
  <p><strong>Live Preview / المعاينة الحية:</strong> <a href="https://atari-retro-hub.vercel.app">https://atari-retro-hub.vercel.app</a></p>
  <p><a href="#english">English</a> • <a href="#العربية">العربية</a> • <a href="#screenshots--معاينة-الواجهة">Screenshots / المعاينة</a></p>
</div>

---

## Screenshots / معاينة الواجهة

### Cartridge Library & Retrovision 80 Preview / مكتبة الشرائط ومعاينة تلفاز Retrovision 80
![Cartridge Library & Retrovision 80 Preview](docs/screenshots/library.png)

### Multicart Menu in CRT TV Frame (1200 in 1) / قائمة الشريط المجمّع داخل إطار التلفاز القديم
![Multicart Menu in CRT TV Frame](docs/screenshots/multicart-menu.png)

### NES Gameplay with CRT Frame & Scanlines / اللعب داخل إطار التلفاز الكلاسيكي مع خطوط CRT
![NES Gameplay with CRT Frame & Scanlines](docs/screenshots/gameplay-crt.png)

### Mobile Handheld Mode (Portrait & Fullscreen Landscape) / وضع الهاتف المحمول (الوضع العمودي وملء الشاشة الأفقي)
<p align="center">
  <img src="docs/screenshots/mobile-portrait.jpg" alt="Mobile Game Boy Portrait Mode" width="260" />
  &nbsp;&nbsp;
  <img src="docs/screenshots/mobile-landscape.jpg" alt="Mobile Handheld Fullscreen Landscape Mode" width="560" />
</p>

---

## English

**Atari Retro Hub** is a personal retro game launcher (**PWA**) featuring an English (`LTR`) and Arabic (`RTL`) interface inspired by the **Atari 2600**, **Famicom**, and 1980s **CRT** televisions. It is designed to run smoothly on desktop and mobile with direct support for gamepads and touch controls.

**Live Demo:** [https://atari-retro-hub.vercel.app](https://atari-retro-hub.vercel.app)

> **Important — Demo Games Only (No Commercial ROMs):**
> This repository includes two original homebrew GBA games included **solely as demos to test the emulator**:
> - **LOSENTO** (`public/roms/losento.gba`) — an original 3-stage GBA platformer.
> - **STELLAR KICK** (`public/roms/stellar-kick.gba`) — an original 60 FPS GBA football penalty shootout (Striker & Goalkeeper modes, 5 rounds + Sudden Death, curve shots, and 3 difficulty levels).
>
> No commercial or original copyrighted games are bundled — you must find and import your own ROM files yourself. Every game you add is saved **locally inside your browser's `IndexedDB`** and launched locally via `URL.createObjectURL`—never uploaded to GitHub, Vercel, or any external server.

### Supported Consoles & Formats

Powered by **[EmulatorJS](https://emulatorjs.org/)** with the following cores:

| Console | Extensions | Core | Aspect Ratio | Notes |
| :--- | :--- | :--- | :--- | :--- |
| **NES / Famicom** | `.nes` | `FCEUmm` | `4:3` | Supports multicarts and automatically detects the `Mapper` number |
| **Game Boy Advance** | `.gba` | `mGBA` | `3:2` | Automatically maps `L1` / `R1` shoulder buttons |
| **Atari 2600** | `.a26`, `.bin` | `Stella 2014` | `4:3` | All face buttons act as the Fire button |
| **Compressed Archives** | `.zip` | Auto-extract (`JSZip`) | Depends on ROM | Extracts all supported ROMs in bulk while filtering duplicates |

> **Note:** On the first launch of each console, your browser needs an internet connection to download the **EmulatorJS** core files from `cdn.emulatorjs.org`.

### Key Features

- **Full Privacy & Local Storage (`IndexedDB`):** Import individual files or a single `.zip` archive with automatic duplicate detection and skipping by filename.
- **Nostalgic Cartridge & Vintage TV Interface:**
  - Displays games as physical plastic cartridges standing on a classic shelf.
  - Preview panel shaped like a retro TV (`RETROVISION 80`) with top antenna and `VHF`/`UHF` dials.
  - **In-game & fullscreen CRT TV frame** that automatically adapts to each console's aspect ratio (`4:3` / `3:2`) with an **instant show/hide toggle** without restarting the game (automatically hidden on mobile to maximize touch controls area).
- **Toggleable CRT Scanlines** effect.
- **Bilingual UI (`English LTR` / `العربية RTL`)** and two themes: **Atari Dark** and **Famicom Light**.
- **Progressive Web App (`PWA`):** Installable on desktop and mobile with a `Service Worker` for faster startup and offline caching of app assets.
- **Complete Organization:** Instant search, console filtering, favorites, recently played, and save/load states (`Save / Load States`) from the emulator toolbar.

### Controls & Gamepad Bridge

Supports **PS4 DualShock 4**, **Xbox**, and most **USB / Bluetooth** controllers directly via the built-in **Gamepad API** bridge (`D-Pad` + `Left Stick`):

| Action | PS4 DualShock 4 | Xbox / Standard |
| :--- | :--- | :--- |
| Directions | `D-Pad` or Left Stick | `D-Pad` or Left Stick |
| `SELECT` (navigate multicart menus) | `Share`, `L2`, or `Touchpad` | `Back/View` or `LT` |
| `START` (start selected game) | `Options` or `R2` | `Start/Menu` or `RT` |
| `A` (Jump / Confirm) | `Cross (X)` | `A` |
| `B` (Fire / Run) | `Circle (O)` or `Square` | `B` or `X` |
| `L` / `R` (**GBA**) | `L1` / `R1` | `LB` / `RB` |
| `Turbo A` / `Turbo B` (**NES**) | `Triangle` / `L1` / `R1` | `Y` / `LB` / `RB` |

> **Tip for activating your controller in the browser:** If your controller is plugged in or paired but shows `Not Connected`, click inside the app page and press **`X`** or **`A`** on the controller to wake it up (a standard browser privacy requirement).
>
> **Tip for PS4 audio on Windows:** Connecting a PS4 controller may cause Windows to switch audio output to `Wireless Controller`. Switch it back to your speakers or headphones from the sound icon in the taskbar.

### Local Development & Vercel Deployment

#### Local Development
```bash
npm install
npm run dev
```

#### Production Build
```bash
npm run build
```

#### Deploy to Vercel
1. Connect this GitHub repository to your Vercel account.
2. Vercel automatically detects **Vite** and applies `vercel.json` to prevent stale caching of `sw.js`.
3. After deploying, open the URL on desktop or mobile, install it as a **PWA**, and import your ROMs once per device.

> **Known limitation:** Because ROM files are stored inside `IndexedDB`, they remain local to each device and do not automatically sync between desktop and mobile. They are only removed if you manually clear `Site Data`.

### Tech Stack
- **React 19 + TypeScript + Vite 6**
- **Tailwind CSS v4**
- **EmulatorJS** (`FCEUmm` / `mGBA` / `Stella 2014`)
- **JSZip** (archive import) + **IndexedDB** (local storage)
- **Native Gamepad API** + **PWA Service Worker**

---

<div dir="rtl">

## العربية

**Atari Retro Hub** هو مُشغّل ألعاب كلاسيكية شخصي (**PWA**) بواجهة عربية (`RTL`) وإنجليزية (`LTR`) مستوحاة من أجهزة **Atari 2600** و**Famicom** وتلفاز الثمانينات (**CRT**)، مصمّم للعمل بسلاسة على الكمبيوتر والهاتف مع دعم مباشر ليد التحكم وأزرار اللمس.

**المعاينة الحية:** [https://atari-retro-hub.vercel.app](https://atari-retro-hub.vercel.app)

> **مهم — ألعاب تجريبية فقط (بدون ألعاب تجارية أصلية):**
> يحتوي هذا المستودع على لعبتين أصليتين لنظام GBA مضافتين **كمجرد ألعاب تجريبية لتجربة المحاكي فقط**:
> - **LOSENTO (لوسينتو)** (`public/roms/losento.gba`) — لعبة منصات أصلية من 3 مراحل.
> - **STELLAR KICK** (`public/roms/stellar-kick.gba`) — لعبة ركلات جزاء كرة قدم أصلية بـ 60 إطار/ثانية (وضعا التسديد وحراسة المرمى، 5 ركلات + الحسم المفاجئ، تسديد ملتف، و3 مستويات صعوبة).
>
> أما الألعاب الأصلية والتجارية فغير مضمّنة إطلاقاً، ويجب عليك البحث عنها بنفسك وإضافتها. جميع الألعاب التي تستوردها تُحفظ **محلياً داخل متصفح جهازك عبر `IndexedDB`** فقط وتُشغَّل محلياً عبر `URL.createObjectURL` دون رفعها إلى GitHub أو Vercel أو أي خادم خارجي.

### الأنظمة والامتدادات المدعومة

يعتمد التطبيق على محرك **[EmulatorJS](https://emulatorjs.org/)** مع النوى التالية:

| النظام / Console | الامتدادات / Extensions | النواة / Core | نسبة العرض / Aspect Ratio | ملاحظات |
| :--- | :--- | :--- | :--- | :--- |
| **NES / Famicom** | `.nes` | `FCEUmm` | `4:3` | يدعم الشرائط المجمّعة (Multicarts) ويكشف رقم الـ `Mapper` تلقائياً |
| **Game Boy Advance** | `.gba` | `mGBA` | `3:2` | يدعم أزرار الكتف `L1` / `R1` تلقائياً |
| **Atari 2600** | `.a26`, `.bin` | `Stella 2014` | `4:3` | جميع أزرار الوجه تعمل كزر إطلاق (Fire) |
| **الأرشيفات المضغوطة** | `.zip` | فك ضغط تلقائي (`JSZip`) | حسب الملف | يستخرج كل ملفات الألعاب المدعومة دفعة واحدة مع تصفية التكرارات |

> **ملاحظة:** في أول تشغيل لكل نظام يحتاج المتصفح اتصالاً بالإنترنت لتحميل ملفات نواة **EmulatorJS** من `cdn.emulatorjs.org`.

### المزايا الرئيسية

- **خصوصية كاملة وتخزين محلي (`IndexedDB`):** استيراد ملفات منفردة أو أرشيف `.zip` واحد، مع كشف وتخطي التكرارات تلقائياً حسب اسم الملف.
- **واجهة نوستالجيا على شكل شرائط وتلفاز قديم:**
  - عرض الألعاب كشرائط بلاستيكية حقيقية تقف على رف كلاسيكي.
  - شاشة معاينة على شكل تلفاز قديم (`RETROVISION 80`) مع هوائي علوي وأزرار `VHF`/`UHF`.
  - **إطار تلفاز قديم أثناء اللعب وملء الشاشة** يتكيّف تلقائياً مع نسبة أبعاد كل جهاز (`4:3` / `3:2`) مع زر **إظهار / إخفاء فوري** دون إعادة تشغيل اللعبة (ويختفي تلقائياً على الهاتف لإتاحة كامل مساحة اللمس).
- **تأثير خطوط الشاشة القديمة (`CRT Scanlines`)** قابل للتشغيل أو الإيقاف.
- **دعم ثنائي اللغة (`العربية RTL` / `English LTR`)** وسمتان: **Atari Dark** و**Famicom Light**.
- **تطبيق ويب تقدّمي (`PWA`):** قابل للتثبيت على الكمبيوتر والهاتف مع `Service Worker` لتسريع الفتح والعمل بدون إنترنت للملفات المخزنة مؤقتاً.
- **تنظيم كامل:** البحث الفوري، الفرز حسب النظام، المفضلة، آخر ما تم لعبه، وحفظ التقدم (`Save / Load States`) من شريط المحاكي.

### التحكم ويد التحكم

يدعم التطبيق **PS4 DualShock 4** و**Xbox** وأغلب أذرع التحكم **USB / Bluetooth** مباشرة عبر جسر **Gamepad API** المدمج (`D-Pad` + العصا اليسرى `Left Stick`):

| الوظيفة | PS4 DualShock 4 | Xbox / Standard |
| :--- | :--- | :--- |
| الاتجاهات | `D-Pad` أو العصا اليسرى | `D-Pad` أو العصا اليسرى |
| `SELECT` (التنقل في قوائم الشرائط) | `Share` أو `L2` أو `Touchpad` | `Back/View` أو `LT` |
| `START` (بدء اللعبة المختارة) | `Options` أو `R2` | `Start/Menu` أو `RT` |
| `A` (قفز / تأكيد) | `Cross (X)` | `A` |
| `B` (إطلاق / جري) | `Circle (O)` أو `Square` | `B` أو `X` |
| `L` / `R` (**GBA**) | `L1` / `R1` | `LB` / `RB` |
| `Turbo A` / `Turbo B` (**NES**) | `Triangle` / `L1` / `R1` | `Y` / `LB` / `RB` |

> **تلميح لتنشيط اليد في المتصفح:** إذا كانت اليد متصلة بجهازك وتظهر `Not Connected`، انقر داخل صفحة التطبيق ثم اضغط زر **`X`** أو **`A`** على اليد لتفعيلها (قيد خصوصية قياسي في المتصفحات).
>
> **تلميح لصوت PS4 على Windows:** عند توصيل يد PS4، قد يحوّل Windows مخرج الصوت تلقائياً إلى `Wireless Controller`. أرجعه إلى سماعاتك من أيقونة الصوت في شريط المهام.

### التشغيل محلياً والنشر على Vercel

#### محلياً
```bash
npm install
npm run dev
```

#### البناء للإنتاج
```bash
npm run build
```

#### النشر على Vercel
1. اربط مستودع GitHub بحسابك على Vercel.
2. سيتعرف Vercel تلقائياً على إعدادات **Vite** ويستخدم `vercel.json` لمنع التخزين المؤقت القديم لملف `sw.js`.
3. بعد النشر، افتح الرابط على الكمبيوتر أو الهاتف وثبّته كـ **PWA** ثم استورد ألعابك مرة واحدة لكل جهاز.

> **قيد معروف:** بما أن ملفات الألعاب تُحفظ داخل `IndexedDB`، فإنها تبقى على كل جهاز على حدة ولا تتزامن تلقائياً بين الكمبيوتر والهاتف، وتُحذف فقط إذا مسحت بيانات الموقع (`Site Data`) يدوياً.

### التقنيات المستخدمة
- **React 19 + TypeScript + Vite 6**
- **Tailwind CSS v4**
- **EmulatorJS** (`FCEUmm` / `mGBA` / `Stella 2014`)
- **JSZip** (استيراد الأرشيفات) + **IndexedDB** (التخزين المحلي)
- **Native Gamepad API** + **PWA Service Worker**

</div>
