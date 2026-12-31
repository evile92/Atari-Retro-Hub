export type GameSystem = 'nes' | 'atari2600' | 'gba';

export type PreviewScene =
  | 'multicart'
  | 'river'
  | 'jungle'
  | 'space'
  | 'maze'
  | 'racing'
  | 'boxing'
  | 'soccer';

export interface GamePalette {
  shellColor: string;
  shellDark: string;
  topBg: string;
  bodyBg: string;
  accent: string;
  label: string;
  text: string;
}

export interface GameItem {
  id: string;
  title: string;
  arabicSubtitle: string;
  englishSubtitle: string;
  system: GameSystem;
  isMulticart: boolean;
  isLocalReady: boolean;
  isUserImported?: boolean;
  fileName: string;
  fileSize: string;
  romUrl?: string;
  mapper?: string;
  year: string;
  publisher: string;
  genreAr: string;
  genreEn: string;
  descriptionAr: string;
  descriptionEn: string;
  palette: GamePalette;
  previewScene: PreviewScene;
  gameCountLabel?: string;
  gameCountLabelEn?: string;
}

// Built-in original homebrew ROM created specifically for Atari Retro Hub.
// Users can also import their own .nes, .a26, .bin, .gba, or .zip files locally into IndexedDB.
export const INITIAL_GAMES: GameItem[] = [
  {
    id: 'losento-gba',
    title: 'LOSENTO',
    arabicSubtitle: 'مغامرة لوسينتو — 3 مراحل',
    englishSubtitle: 'Losento Adventure — 3 Stages',
    system: 'gba',
    isMulticart: false,
    isLocalReady: true,
    fileName: 'losento.gba',
    fileSize: '128 KB',
    romUrl: '/roms/losento.gba?v=2',
    mapper: 'GBA 32-bit',
    year: '2026',
    publisher: 'ATARI RETRO HUB',
    genreAr: 'منصات ومغامرة',
    genreEn: 'Platformer',
    descriptionAr:
      'لعبة منصات أصلية مصممة خصيصاً لـ Atari Retro Hub! تحكّم بـ لوسينتو عبر 3 مراحل (المرج، غابة الغروب، المعبر الليلي)، واجه الدعسوقة والخنافس والعصافير، وتناول التفاحة الخضراء لزيادة القوة والتفاحة الحمراء لإطلاق كرات الطاقة بزر B.',
    descriptionEn:
      'An original 3-stage GBA platformer built for Atari Retro Hub! Guide Losento across Meadow, Sunset Woods, and Starlight Keep, stomp Ladybugs, Beetles, and Birds, eat Green Apples for extra strength, and Red Apples to fire energy orbs with B.',
    palette: {
      shellColor: '#2e4f38',
      shellDark: '#1d3424',
      topBg: '#182b1e',
      bodyBg: '#2f5241',
      accent: '#e6b13e',
      label: '#f0ead6',
      text: '#fff8ea',
    },
    previewScene: 'jungle',
  },
  {
    id: 'stellar-kick-gba',
    title: 'STELLAR KICK',
    arabicSubtitle: 'ضربات الجزاء الاحترافية — بطولة',
    englishSubtitle: 'Penalty Shootout Championship',
    system: 'gba',
    isMulticart: false,
    isLocalReady: true,
    fileName: 'stellar-kick.gba',
    fileSize: '128 KB',
    romUrl: '/roms/stellar-kick.gba?v=1',
    mapper: 'GBA 32-bit',
    year: '2026',
    publisher: 'ATARI RETRO HUB',
    genreAr: 'رياضة • كرة قدم',
    genreEn: 'Sports • Football',
    descriptionAr:
      'لعبة ركلات جزاء أصلية بجودة عالية على نظام GBA! تحكّم بزاوية التسديد والقوة والدقّة والالتفاف (L/R)، وبدّل بين التسديد وحراسة المرمى في بطولة من 5 ركلات + ركلات الحسم المفاجئة، مع 3 مستويات صعوبة وملعب ليلي بـ 60 إطار/ثانية.',
    descriptionEn:
      'An original high-craft GBA penalty shootout! Dial in aim, power precision, and curve (L/R), alternating between Striker and Goalkeeper across a 5-round championship with Sudden Death, 3 difficulty tiers, and a 60 FPS night stadium.',
    palette: {
      shellColor: '#1b3152',
      shellDark: '#0f1e34',
      topBg: '#0c1627',
      bodyBg: '#175432',
      accent: '#f0b949',
      label: '#f2f5f9',
      text: '#fff8ea',
    },
    previewScene: 'soccer',
  },
];

export const PALETTE_PRESETS: GamePalette[] = [
  {
    shellColor: '#9e2b20',
    shellDark: '#6f1c14',
    topBg: '#2e1a15',
    bodyBg: '#8d2a1d',
    accent: '#e6a82e',
    label: '#f5ebd6',
    text: '#fff8ea',
  },
  {
    shellColor: '#1f5661',
    shellDark: '#133940',
    topBg: '#162629',
    bodyBg: '#245861',
    accent: '#e89d3c',
    label: '#f5ebd6',
    text: '#fff8ea',
  },
  {
    shellColor: '#99621d',
    shellDark: '#694110',
    topBg: '#2b201b',
    bodyBg: '#7a4b1f',
    accent: '#f0b949',
    label: '#f5ebd6',
    text: '#fff8ea',
  },
  {
    shellColor: '#2e4f38',
    shellDark: '#1d3424',
    topBg: '#182b1e',
    bodyBg: '#2f5241',
    accent: '#e6b13e',
    label: '#f0ead6',
    text: '#fff8ea',
  },
  {
    shellColor: '#333a5c',
    shellDark: '#20253d',
    topBg: '#1a2232',
    bodyBg: '#2b3a55',
    accent: '#e56f3c',
    label: '#f2e8d5',
    text: '#fff8ea',
  },
  {
    shellColor: '#24201d',
    shellDark: '#151210',
    topBg: '#1c1815',
    bodyBg: '#6e2a1f',
    accent: '#e6a82e',
    label: '#f5ebd6',
    text: '#fff8ea',
  },
];

const KNOWN_NES_MULTICART_MAPPERS = new Set([
  15, 52, 58, 60, 62, 176, 200, 201, 202, 203, 212, 213, 225, 226, 227, 228, 229,
  230, 231, 232, 233, 235, 255,
]);

export function extractRomTitle(fileName: string): string {
  const cleaned = fileName
    .replace(/\.(nes|a26|bin|gba)$/i, '')
    .replace(/[_-]+/g, ' ')
    .replace(/\s+/g, ' ')
    .trim();
  return (cleaned || fileName).toUpperCase();
}

export function detectIsMulticart(titleOrFileName: string, mapper?: string): boolean {
  if (/(?:\d+\s*[-_ ]?\s*in\s*[-_ ]?\s*1\b|\bmulticart\b|\bmulti[-_ ]?cart\b)/i.test(titleOrFileName)) {
    return true;
  }
  if (mapper) {
    const match = /^Mapper\s+(\d+)$/i.exec(mapper.trim());
    if (match && KNOWN_NES_MULTICART_MAPPERS.has(Number(match[1]))) {
      return true;
    }
  }
  return false;
}

export function normalizeUserGame(game: GameItem): GameItem {
  if (!game.isUserImported) return game;

  const fullTitle = extractRomTitle(game.fileName);
  const title =
    fullTitle.length > game.title.length && fullTitle.startsWith(game.title.trim())
      ? fullTitle
      : game.title;

  const isMulticart =
    game.isMulticart ||
    detectIsMulticart(title, game.mapper) ||
    detectIsMulticart(game.fileName, game.mapper);

  const rawYear = (game.year || '').trim().toUpperCase();
  const year = ['NES', 'GBA', '2600'].includes(rawYear) ? '' : game.year;

  if (isMulticart && !game.isMulticart) {
    return {
      ...game,
      title,
      year,
      isMulticart: true,
      arabicSubtitle: 'شريط مجمّع محفوظ على جهازك',
      englishSubtitle: 'Multicart saved on your device',
      publisher: 'Multicart ROM',
      genreAr: 'مجموعة ألعاب',
      genreEn: 'Multicart Pack',
      previewScene: 'multicart',
    };
  }

  if (title !== game.title || year !== game.year) {
    return {
      ...game,
      title,
      year,
    };
  }

  return game;
}

export function formatFileSize(bytes: number): string {
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${Math.round(bytes / 1024)} KB`;
  return `${(bytes / (1024 * 1024)).toFixed(1)} MB`;
}

/**
 * Reads standard iNES 16-byte header ("NES\x1a") to detect the real cartridge mapper number.
 */
export function detectNesMapper(buffer: ArrayBuffer): string | undefined {
  if (buffer.byteLength < 16) return undefined;
  const bytes = new Uint8Array(buffer, 0, 16);
  const isINes =
    bytes[0] === 0x4e && bytes[1] === 0x45 && bytes[2] === 0x53 && bytes[3] === 0x1a;
  if (!isINes) return undefined;
  const mapper = ((bytes[6] & 0xf0) >> 4) | (bytes[7] & 0xf0);
  return `Mapper ${mapper}`;
}
