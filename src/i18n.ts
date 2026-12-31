export type Language = 'ar' | 'en';

export interface Translations {
  docTitle: string;
  brandSubtitle: string;
  navAria: string;
  bottomNavAria: string;
  navHome: string;
  navGames: string;
  navFavorites: string;
  navSettings: string;
  navAdd: string;
  searchPlaceholder: string;
  searchPlaceholderMobile: string;
  searchAria: string;
  clearSearch: string;
  openSearch: string;
  toLightTitle: string;
  toDarkTitle: string;
  toLightAria: string;
  toDarkAria: string;
  langToggleLabel: string;
  langToggleTitle: string;

  catAll: string;
  catMulticart: string;
  catNes: string;
  catAtari2600: string;
  catGba: string;
  catFavorites: string;
  catRecent: string;
  importGamesBtn: string;
  supportedFormatsPrefix: string;
  supportedFormatsAnd: string;

  gamepadConnected: string;
  gamepadDisconnected: string;
  dedupBadge: (count: number) => string;
  mobileSavedCount: (count: number) => string;
  mobileGamepadConnected: string;
  mobileGamepadTouch: string;
  mobileLocalNote: string;

  emptyLibTitle: string;
  emptyLibBody: string;
  emptyLibCta: string;
  emptyLibNote: string;

  homeEyebrow: string;
  homeHeading: string;
  homeBodyPrefix: string;
  homeBodySuffix: string;
  homeLaunch: string;

  emptyTitle: string;
  emptyBody: string;
  showAllBtn: string;

  addFavAria: string;
  removeFavAria: string;
  detailMobileTitle: string;
  closeAria: string;
  readyBadge: string;
  specSystem: string;
  specSize: string;
  specChip: string;
  specFileName: string;
  playBtn: string;
  gamepadSettingsTitle: string;
  gamepadSettingsConnectedTitle: string;
  removeFromLib: string;
  selectPrompt: string;

  importTitle: string;
  importDescPrefix: string;
  importDescOr: string;
  importDescSuffix: string;
  importSaving: string;
  importDropTitle: string;
  importDropHint: string;
  importError: string;
  importAdded: (added: number, skipped: number, invalid: number, failed: number) => string;
  importNoneAdded: (skipped: number, invalid: number) => string;
  importStorageNote: string;
  doneBtn: string;

  playerCloseAria: string;
  playerTitlePrefix: string;
  playerPadConnected: string;
  playerPadFallback: string;
  playerRestart: string;
  playerTvFrame: string;
  playerTvFrameHide: string;
  playerTvFrameShow: string;
  playerShellClassic: string;
  playerShellCharcoal: string;
  playerShellSlate: string;
  playerShellToggleTitle: string;
  playerControls: string;
  playerPausedBadge: string;
  playerResumeBtn: string;
  playerEnterFs: string;
  playerExitFs: string;
  playerLoading: string;
  playerMissingRom: string;
  playerReadError: string;
  playerCantLaunch: string;
  playerAddRomBtn: string;
  playerCloseBtn: string;
  playerHintMain: string;
  playerHintSub: string;
  playerPreviewBadge: string;
  playerPreviewTitle: string;
  playerPreviewBody: string;
  playerBackBtn: string;

  settingsTitle: string;
  settingsSubtitle: string;
  gamepadHeading: string;
  gamepadReady: string;
  gamepadNotConnected: string;
  gamepadDetectedPrefix: string;
  gamepadDetectedSuffix: string;
  gamepadConnectHint: string;
  gamepadWakeTip: string;
  displayHeading: string;
  themeLabel: string;
  themeHint: string;
  themeDark: string;
  themeLight: string;
  langLabel: string;
  langHint: string;
  crtLabel: string;
  crtHint: string;
  tvFrameLabel: string;
  tvFrameHint: string;
}

export const TRANSLATIONS: Record<Language, Translations> = {
  ar: {
    docTitle: 'Atari Retro Hub — مُشغّل ألعاب الأتاري',
    brandSubtitle: 'مُشغّل ألعاب الأتاري الكلاسيكية',
    navAria: 'التنقل الرئيسي',
    bottomNavAria: 'شريط التنقل السفلي',
    navHome: 'الرئيسية',
    navGames: 'الألعاب',
    navFavorites: 'المفضلة',
    navSettings: 'الإعدادات',
    navAdd: 'إضافة',
    searchPlaceholder: 'ابحث عن لعبة...',
    searchPlaceholderMobile: 'ابحث عن لعبة أو شريط...',
    searchAria: 'ابحث عن لعبة',
    clearSearch: 'مسح البحث',
    openSearch: 'فتح البحث',
    toLightTitle: 'وضع فاميكوم فاتح',
    toDarkTitle: 'وضع أتاري داكن',
    toLightAria: 'التبديل للوضع الفاتح الكلاسيكي',
    toDarkAria: 'التبديل للوضع الداكن',
    langToggleLabel: 'EN',
    langToggleTitle: 'Switch to English',

    catAll: 'كل الألعاب',
    catMulticart: 'شرائط مجمّعة',
    catNes: 'NES / الفاميكوم',
    catAtari2600: 'أتاري 2600',
    catGba: 'قيم بوي أدفانس',
    catFavorites: 'المفضلة',
    catRecent: 'آخر ما تم لعبه',
    importGamesBtn: 'إضافة ألعاب',
    supportedFormatsPrefix: 'يدعم ملفات',
    supportedFormatsAnd: 'و',

    gamepadConnected: 'يد التحكم متصلة',
    gamepadDisconnected: 'يد التحكم غير متصلة',
    dedupBadge: (count) => `تصفية التكرارات مفعّلة • ${count} ألعاب محفوظة`,
    mobileSavedCount: (count) => `${count} ألعاب محفوظة`,
    mobileGamepadConnected: 'يد متصلة',
    mobileGamepadTouch: 'اللمس',
    mobileLocalNote: 'محفوظ محلياً على جهازك • يعمل بدون إنترنت',

    emptyLibTitle: 'رفّ الألعاب فارغ حالياً',
    emptyLibBody:
      'لأسباب قانونية وحفظاً للخصوصية، لا يحتوي التطبيق على أي ملفات ألعاب مدمجة. أضف ملفاتك بصيغة .nes أو .a26 أو .bin أو .gba أو ملف .zip واحد يجمعها كلها.',
    emptyLibCta: 'استيراد ألعابك الآن',
    emptyLibNote: 'تُحفظ الألعاب محلياً داخل متصفحك (IndexedDB) وتبقى جاهزة للعب فوراً بدون إنترنت.',

    homeEyebrow: 'مكتبتك الشخصية جاهزة للتنظيم',
    homeHeading: 'كل ألعابك الكلاسيكية في مكان واحد',
    homeBodyPrefix: 'ألعابك تُحفظ محلياً داخل',
    homeBodySuffix: 'في متصفحك فقط، ولا تُرفع لأي خادم خارجي.',
    homeLaunch: 'تشغيل',

    emptyTitle: 'لا توجد ألعاب مطابقة',
    emptyBody: 'جرّب تغيير عبارة البحث أو اختيار تصنيف آخر من القائمة.',
    showAllBtn: 'عرض كل الألعاب',

    addFavAria: 'إضافة إلى المفضلة',
    removeFavAria: 'إزالة من المفضلة',
    detailMobileTitle: 'تفاصيل الشريط',
    closeAria: 'إغلاق',
    readyBadge: 'جاهز للعب',
    specSystem: 'النظام',
    specSize: 'الحجم',
    specChip: 'الشريحة',
    specFileName: 'اسم الملف',
    playBtn: 'تشغيل اللعبة',
    gamepadSettingsTitle: 'إعدادات يد التحكم',
    gamepadSettingsConnectedTitle: 'يد التحكم متصلة — عرض الإعدادات',
    removeFromLib: 'حذف من المكتبة',
    selectPrompt: 'اختر شريطاً لعرض تفاصيله وتجهيز التشغيل',

    importTitle: 'إضافة ألعاب إلى المكتبة',
    importDescPrefix: 'اسحب ملفات الألعاب (',
    importDescOr: 'أو',
    importDescSuffix: ') أو ملف .zip واحد يجمعها كلها. تُحفظ محلياً في المتصفح وتُصفّى التكرارات تلقائياً.',
    importSaving: 'جارٍ حفظ الملفات محلياً...',
    importDropTitle: 'اضغط لاختيار الملفات أو اسحبها هنا',
    importDropHint: 'تبقى جميع ملفاتك على جهازك ولا تُرفع لأي خادم خارجي',
    importError: 'تعذّر حفظ الملف محلياً. تأكد من توفر مساحة كافية في المتصفح أو جرّب متصفحاً حديثاً.',
    importAdded: (added, skipped, invalid, failed) =>
      `تم حفظ ${added} لعبة محلياً وجاهزة للتشغيل فوراً${
        skipped > 0 ? ` • تم تخطي ${skipped} مكررة` : ''
      }${invalid > 0 ? ` • ${invalid} صيغة غير مدعومة` : ''}${
        failed > 0 ? ` • فشل حفظ ${failed}` : ''
      }`,
    importNoneAdded: (skipped, invalid) =>
      `لم تتم إضافة ملفات جديدة${skipped > 0 ? ` • ${skipped} ملفات مكررة` : ''}${
        invalid > 0 ? ` • ${invalid} صيغة غير مدعومة` : ''
      }`,
    importStorageNote: 'تخزين محلي آمن داخل',
    doneBtn: 'تم',

    playerCloseAria: 'إغلاق المشغّل',
    playerTitlePrefix: 'شاشة تشغيل',
    playerPadConnected: 'يد التحكم متصلة',
    playerPadFallback: 'لوحة المفاتيح / لمس',
    playerRestart: 'إعادة تشغيل',
    playerTvFrame: 'إطار التلفاز',
    playerTvFrameHide: 'إخفاء إطار التلفاز',
    playerTvFrameShow: 'إظهار إطار التلفاز',
    playerShellClassic: 'غيم بوي كلاسيكي',
    playerShellCharcoal: 'فحمي برتقالي',
    playerShellSlate: 'أزرق ليلي عصري',
    playerShellToggleTitle: 'تبديل لون إطار اليد',
    playerControls: 'التحكم',
    playerPausedBadge: 'متوقفة مؤقتاً',
    playerResumeBtn: 'متابعة اللعب',
    playerEnterFs: 'ملء الشاشة',
    playerExitFs: 'إنهاء ملء الشاشة',
    playerLoading: 'جارٍ تجهيز ملف اللعبة...',
    playerMissingRom:
      'لم يُعثر على ملف اللعبة المحفوظ محلياً. قد تكون بيانات المتصفح مُسحت — أعد إضافته من جديد.',
    playerReadError: 'تعذّر قراءة ملف اللعبة من ذاكرة المتصفح.',
    playerCantLaunch: 'تعذّر تشغيل اللعبة',
    playerAddRomBtn: 'إضافة ملف اللعبة',
    playerCloseBtn: 'إغلاق',
    playerHintMain:
      'القائمة والبدء: Share أو L2 للاختيار (Select) • Options أو R2 للبدء (Start) | اللعب: الأسهم أو العصا • X للقفز • O/Square للإطلاق',
    playerHintSub: 'حفظ التقدم (Save/Load) والصوت من شريط المحاكي بالأسفل',
    playerPreviewBadge: 'بطاقة معاينة فقط',
    playerPreviewTitle: 'هذه البطاقة لا تحتوي على ملف تشغيل بعد',
    playerPreviewBody: 'يمكنك استيراد ملف اللعبة من جهازك لتشغيلها هنا مباشرة.',
    playerBackBtn: 'العودة للمكتبة',

    settingsTitle: 'الإعدادات والتحكم',
    settingsSubtitle: 'خصّص مظهر المكتبة واللغة واختبر يد التحكم المتصلة بجهازك.',
    gamepadHeading: 'يد التحكم (Gamepad)',
    gamepadReady: 'متصلة وجاهزة',
    gamepadNotConnected: 'غير متصلة حالياً',
    gamepadDetectedPrefix: 'تم التعرف على:',
    gamepadDetectedSuffix: 'اضغط أي زر لاختبار الاستجابة.',
    gamepadConnectHint:
      'وصّل يد التحكم عبر USB أو Bluetooth ثم اضغط أي زر عليها ليتم التعرف عليها تلقائياً داخل المتصفح.',
    gamepadWakeTip:
      'تلميح: إذا كانت اليد متصلة بالجهاز ولم تظهر هنا، انقر داخل الصفحة ثم اضغط زر X أو A على اليد لتنشيطها في المتصفح.',
    displayHeading: 'المظهر والعرض',
    themeLabel: 'سمة الواجهة',
    themeHint: 'الوضع الداكن مثالي لجلسات اللعب الطويلة',
    themeDark: 'داكن',
    themeLight: 'فاتح',
    langLabel: 'لغة الواجهة',
    langHint: 'بدّل بين العربية والإنجليزية مع عكس اتجاه الشاشة تلقائياً',
    crtLabel: 'خطوط شاشة التلفاز القديم (CRT)',
    crtHint: 'إضافة لمسة نوستالجيا خفيفة على شاشة المعاينة والتشغيل',
    tvFrameLabel: 'إطار التلفاز القديم أثناء اللعب',
    tvFrameHint: 'عرض شاشة اللعب داخل تلفاز الثمانينات (بما في ذلك ملء الشاشة على الكمبيوتر)',
  },
  en: {
    docTitle: 'Atari Retro Hub — Personal Retro Launcher',
    brandSubtitle: 'Classic Retro Game Launcher',
    navAria: 'Main navigation',
    bottomNavAria: 'Bottom navigation',
    navHome: 'Home',
    navGames: 'Games',
    navFavorites: 'Favorites',
    navSettings: 'Settings',
    navAdd: 'Import',
    searchPlaceholder: 'Search games...',
    searchPlaceholderMobile: 'Search games or cartridges...',
    searchAria: 'Search games',
    clearSearch: 'Clear search',
    openSearch: 'Open search',
    toLightTitle: 'Famicom Light Theme',
    toDarkTitle: 'Atari Dark Theme',
    toLightAria: 'Switch to light theme',
    toDarkAria: 'Switch to dark theme',
    langToggleLabel: 'عربي',
    langToggleTitle: 'التبديل إلى العربية',

    catAll: 'All Games',
    catMulticart: 'Multicarts',
    catNes: 'NES / Famicom',
    catAtari2600: 'Atari 2600',
    catGba: 'Game Boy Advance',
    catFavorites: 'Favorites',
    catRecent: 'Recently Played',
    importGamesBtn: 'Import Games',
    supportedFormatsPrefix: 'Supports',
    supportedFormatsAnd: 'and',

    gamepadConnected: 'Controller Connected',
    gamepadDisconnected: 'No Controller',
    dedupBadge: (count) => `Deduplicated • ${count} local game(s)`,
    mobileSavedCount: (count) => `${count} saved`,
    mobileGamepadConnected: 'Pad Ready',
    mobileGamepadTouch: 'Touch',
    mobileLocalNote: 'Stored locally on your device • Works offline',

    emptyLibTitle: 'Your cartridge shelf is empty',
    emptyLibBody:
      'For privacy and copyright safety, no ROM files are bundled with this app. Import your own .nes, .a26, .bin, .gba files or a single .zip archive containing them all.',
    emptyLibCta: 'Import Your Games',
    emptyLibNote: 'Files stay locally inside your browser (IndexedDB) and work offline once cached.',

    homeEyebrow: 'Personal library ready',
    homeHeading: 'All your classic cartridges in one shelf',
    homeBodyPrefix: 'Your ROMs stay locally inside',
    homeBodySuffix: 'on this device only and are never uploaded anywhere.',
    homeLaunch: 'Play',

    emptyTitle: 'No matching games',
    emptyBody: 'Try changing your search query or selecting another category.',
    showAllBtn: 'Show All Games',

    addFavAria: 'Add to favorites',
    removeFavAria: 'Remove from favorites',
    detailMobileTitle: 'Cartridge Details',
    closeAria: 'Close',
    readyBadge: 'Ready to Play',
    specSystem: 'System',
    specSize: 'Size',
    specChip: 'Chip / Mapper',
    specFileName: 'File Name',
    playBtn: 'Play Game',
    gamepadSettingsTitle: 'Controller Settings',
    gamepadSettingsConnectedTitle: 'Controller Connected — Settings',
    removeFromLib: 'Remove from Library',
    selectPrompt: 'Select a cartridge to inspect and play',

    importTitle: 'Import Games to Library',
    importDescPrefix: 'Drop ROM files (',
    importDescOr: 'or',
    importDescSuffix: ') or a single .zip archive. Saved locally in your browser with auto-deduplication.',
    importSaving: 'Saving files locally...',
    importDropTitle: 'Click to browse or drag & drop ROMs',
    importDropHint: 'All files stay on your device and are never uploaded externally',
    importError: 'Could not save the file locally. Make sure browser storage has space available.',
    importAdded: (added, skipped, invalid, failed) =>
      `Saved ${added} game(s) locally and ready to play${
        skipped > 0 ? ` • ${skipped} duplicate(s) skipped` : ''
      }${invalid > 0 ? ` • ${invalid} unsupported` : ''}${
        failed > 0 ? ` • ${failed} failed` : ''
      }`,
    importNoneAdded: (skipped, invalid) =>
      `No new files added${skipped > 0 ? ` • ${skipped} duplicate(s)` : ''}${
        invalid > 0 ? ` • ${invalid} unsupported` : ''
      }`,
    importStorageNote: 'Stored locally in',
    doneBtn: 'Done',

    playerCloseAria: 'Close player',
    playerTitlePrefix: 'Playing',
    playerPadConnected: 'Controller Connected',
    playerPadFallback: 'Keyboard / Touch',
    playerRestart: 'Restart',
    playerTvFrame: 'TV Frame',
    playerTvFrameHide: 'Hide TV Frame',
    playerTvFrameShow: 'Show TV Frame',
    playerShellClassic: 'Classic Game Boy',
    playerShellCharcoal: 'Charcoal & Gold',
    playerShellSlate: 'Night Blue Modern',
    playerShellToggleTitle: 'Switch handheld shell theme',
    playerControls: 'Controls',
    playerPausedBadge: 'Paused',
    playerResumeBtn: 'Resume Game',
    playerEnterFs: 'Fullscreen',
    playerExitFs: 'Exit Fullscreen',
    playerLoading: 'Loading cartridge...',
    playerMissingRom:
      'Could not find the saved ROM file locally. Browser data may have been cleared — please re-import it.',
    playerReadError: 'Failed to read ROM file from browser storage.',
    playerCantLaunch: 'Could not launch game',
    playerAddRomBtn: 'Import ROM File',
    playerCloseBtn: 'Close',
    playerHintMain:
      'Menus: Share / L2 = Select • Options / R2 = Start | Gameplay: D-Pad / Stick • X = Jump • O/Square = Action',
    playerHintSub: 'Save/Load states & audio controls are in the emulator bar below',
    playerPreviewBadge: 'Preview Only',
    playerPreviewTitle: 'No ROM file attached yet',
    playerPreviewBody: 'Import this ROM file from your device to launch it directly here.',
    playerBackBtn: 'Back to Library',

    settingsTitle: 'Settings & Controls',
    settingsSubtitle: 'Customize theme, language, and test your connected controller.',
    gamepadHeading: 'Gamepad Controller',
    gamepadReady: 'Connected & Ready',
    gamepadNotConnected: 'Not Connected',
    gamepadDetectedPrefix: 'Detected:',
    gamepadDetectedSuffix: 'Press any button to test input.',
    gamepadConnectHint:
      'Connect your controller via USB or Bluetooth, then press any button for automatic browser detection.',
    gamepadWakeTip:
      'Tip: If your controller is already paired but shows Not Connected, click anywhere on the page and press X or A on the controller to wake it up.',
    displayHeading: 'Display & Language',
    themeLabel: 'Interface Theme',
    themeHint: 'Dark mode is comfortable for longer play sessions',
    themeDark: 'Dark',
    themeLight: 'Light',
    langLabel: 'Language',
    langHint: 'Switch between Arabic (RTL) and English (LTR) instantly',
    crtLabel: 'CRT Scanlines',
    crtHint: 'Adds a subtle retro TV scanline texture on preview and player screens',
    tvFrameLabel: 'Retro TV Frame in Player',
    tvFrameHint: 'Wraps the live game screen in an 80s woodgrain CRT cabinet (including fullscreen on desktop)',
  },
};
