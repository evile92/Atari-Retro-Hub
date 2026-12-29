import { useRef, useState } from 'react';
import JSZip from 'jszip';
import { AlertTriangle, CheckCircle2, FolderPlus, Loader2, Upload, X } from 'lucide-react';
import type { GameItem, GameSystem } from '../data/games';
import { PALETTE_PRESETS, detectNesMapper, formatFileSize } from '../data/games';
import { saveRomBlob } from '../utils/romStorage';
import { TRANSLATIONS, type Language } from '../i18n';

interface ImportModalProps {
  lang: Language;
  open: boolean;
  existingFileNames: string[];
  onClose: () => void;
  onImportGames: (games: GameItem[]) => void;
}

const VALID_EXTENSIONS = ['.nes', '.a26', '.bin', '.gba'];

function getBaseFileName(path: string): string {
  const parts = path.split(/[/\\]/);
  return parts[parts.length - 1] || path;
}

async function buildGameFromBlob(
  id: string,
  fileName: string,
  matchedExt: string,
  blob: Blob,
  paletteIndex: number
): Promise<GameItem> {
  const system: GameSystem =
    matchedExt === '.nes' ? 'nes' : matchedExt === '.gba' ? 'gba' : 'atari2600';
  let mapper: string | undefined;
  if (system === 'nes') {
    try {
      const headerSlice = await blob.slice(0, 16).arrayBuffer();
      mapper = detectNesMapper(headerSlice);
    } catch {
      mapper = undefined;
    }
  }

  const baseTitle = fileName.replace(/\.(nes|a26|bin|gba)$/i, '').replace(/[_-]+/g, ' ').trim();
  const isMulticart = /\bin\s*1\b/i.test(baseTitle);
  const palette = PALETTE_PRESETS[paletteIndex % PALETTE_PRESETS.length];

  return {
    id,
    title: (baseTitle || fileName).toUpperCase().slice(0, 20),
    arabicSubtitle: isMulticart
      ? 'شريط مجمّع محفوظ على جهازك'
      : system === 'gba'
        ? 'لعبة Game Boy Advance محفوظة على جهازك'
        : 'لعبة محفوظة على جهازك',
    englishSubtitle: isMulticart
      ? 'Multicart saved on your device'
      : system === 'gba'
        ? 'Game Boy Advance ROM saved locally'
        : 'Saved on your device',
    system,
    isMulticart,
    isLocalReady: false,
    isUserImported: true,
    fileName,
    fileSize: formatFileSize(blob.size),
    mapper,
    year: system === 'nes' ? 'NES' : system === 'gba' ? 'GBA' : '2600',
    publisher: isMulticart ? 'Multicart ROM' : system === 'gba' ? 'GBA ROM' : 'Local ROM',
    genreAr: isMulticart ? 'مجموعة ألعاب' : system === 'gba' ? 'مغامرات / أركيد' : 'أركيد',
    genreEn: isMulticart ? 'Multicart Pack' : system === 'gba' ? 'GBA Game' : 'Arcade',
    descriptionAr:
      'تم حفظ ملف اللعبة محلياً داخل المتصفح (IndexedDB) وهي جاهزة للتشغيل الفوري بالصوت ويد التحكم دون رفعها لأي خادم خارجي.',
    descriptionEn:
      'Saved locally inside your browser (IndexedDB) and ready to play immediately with audio and controller support — never uploaded externally.',
    palette,
    previewScene: isMulticart ? 'multicart' : system === 'gba' ? 'jungle' : system === 'nes' ? 'maze' : 'space',
  };
}

export function ImportModal({
  lang,
  open,
  existingFileNames,
  onClose,
  onImportGames,
}: ImportModalProps) {
  const t = TRANSLATIONS[lang];
  const inputRef = useRef<HTMLInputElement>(null);
  const [dragging, setDragging] = useState(false);
  const [saving, setSaving] = useState(false);
  const [errorMsg, setErrorMsg] = useState<string | null>(null);
  const [result, setResult] = useState<{
    added: number;
    skippedDuplicates: number;
    invalid: number;
    failed: number;
  } | null>(null);

  if (!open) return null;

  const processFiles = async (fileList: FileList | null) => {
    if (!fileList || fileList.length === 0 || saving) return;

    setSaving(true);
    setErrorMsg(null);
    setResult(null);

    const existingLower = new Set(existingFileNames.map((n) => n.toLowerCase()));
    const newGames: GameItem[] = [];
    let skippedDuplicates = 0;
    let invalid = 0;
    let failed = 0;
    let seq = 0;

    const saveSingleEntry = async (entryName: string, blob: Blob) => {
      const cleanName = getBaseFileName(entryName);
      const lowerName = cleanName.toLowerCase();
      const matchedExt = VALID_EXTENSIONS.find((ext) => lowerName.endsWith(ext));
      if (!matchedExt) {
        invalid += 1;
        return;
      }
      if (existingLower.has(lowerName)) {
        skippedDuplicates += 1;
        return;
      }

      seq += 1;
      const id = `user-${Date.now()}-${seq}`;
      try {
        await saveRomBlob(id, blob);
      } catch {
        failed += 1;
        return;
      }

      existingLower.add(lowerName);
      const game = await buildGameFromBlob(
        id,
        cleanName,
        matchedExt,
        blob,
        existingLower.size - 1
      );
      newGames.push(game);
    };

    const files = Array.from(fileList);
    for (let index = 0; index < files.length; index += 1) {
      const file = files[index];
      const lowerName = file.name.toLowerCase();

      if (lowerName.endsWith('.zip')) {
        try {
          const zip = await JSZip.loadAsync(file);
          const entries = Object.values(zip.files).filter(
            (entry) => !entry.dir && !entry.name.startsWith('__MACOSX/')
          );
          for (let e = 0; e < entries.length; e += 1) {
            const entry = entries[e];
            const entryBase = getBaseFileName(entry.name).toLowerCase();
            if (!VALID_EXTENSIONS.some((ext) => entryBase.endsWith(ext))) {
              continue;
            }
            const blob = await entry.async('blob');
            await saveSingleEntry(entry.name, blob);
          }
        } catch {
          failed += 1;
        }
        continue;
      }

      await saveSingleEntry(file.name, file);
    }

    if (newGames.length > 0) {
      onImportGames(newGames);
    }
    if (failed > 0 && newGames.length === 0) {
      setErrorMsg(t.importError);
    }
    setResult({ added: newGames.length, skippedDuplicates, invalid, failed });
    setSaving(false);
  };

  const handleClose = () => {
    if (saving) return;
    setResult(null);
    setErrorMsg(null);
    onClose();
  };

  return (
    <div
      className="fixed inset-0 z-50 flex items-center justify-center bg-black/65 p-4"
      onClick={handleClose}
    >
      <div
        role="dialog"
        aria-modal="true"
        aria-labelledby="import-modal-title"
        className="w-full max-w-md rounded-2xl border-2 border-[var(--border-subtle)] bg-[var(--bg-surface)] p-5 retro-card-shadow"
        onClick={(e) => e.stopPropagation()}
      >
        <div className="flex items-center justify-between gap-2 pb-3 border-b border-[var(--border-subtle)]">
          <div className="flex items-center gap-2">
            <FolderPlus className="h-5 w-5 text-[var(--accent)]" strokeWidth={1.75} />
            <h3 id="import-modal-title" className="text-base font-bold text-[var(--text-primary)]">
              {t.importTitle}
            </h3>
          </div>
          <button
            type="button"
            onClick={handleClose}
            aria-label={t.closeAria}
            disabled={saving}
            className="flex h-8 w-8 items-center justify-center rounded-lg border border-[var(--border-subtle)] bg-[var(--bg-elevated)] text-[var(--text-secondary)] hover:text-[var(--text-primary)] disabled:opacity-50"
          >
            <X className="h-4 w-4" strokeWidth={1.75} />
          </button>
        </div>

        <p className="mt-3 text-xs leading-relaxed text-[var(--text-secondary)]">
          {t.importDescPrefix}
          <bdi dir="ltr">.nes</bdi>، <bdi dir="ltr">.a26</bdi>، <bdi dir="ltr">.bin</bdi>{' '}
          {t.importDescOr} <bdi dir="ltr">.gba</bdi>
          {t.importDescSuffix}
        </p>

        <div
          onDragOver={(e) => {
            e.preventDefault();
            if (!saving) setDragging(true);
          }}
          onDragLeave={() => setDragging(false)}
          onDrop={(e) => {
            e.preventDefault();
            setDragging(false);
            void processFiles(e.dataTransfer.files);
          }}
          onClick={() => !saving && inputRef.current?.click()}
          className={`mt-4 flex flex-col items-center justify-center gap-2.5 rounded-xl border-2 border-dashed p-7 text-center transition-colors ${
            saving
              ? 'border-[var(--border-subtle)] bg-[var(--bg-canvas)] opacity-75 cursor-wait'
              : dragging
                ? 'border-[var(--accent)] bg-[var(--accent-soft)] cursor-pointer'
                : 'border-[var(--border-strong)] bg-[var(--bg-canvas)] hover:border-[var(--accent)] cursor-pointer'
          }`}
        >
          {saving ? (
            <Loader2 className="h-8 w-8 animate-spin text-[var(--accent-gold)]" strokeWidth={1.8} />
          ) : (
            <Upload className="h-8 w-8 text-[var(--accent)]" strokeWidth={1.6} />
          )}
          <div className="text-sm font-semibold text-[var(--text-primary)]">
            {saving ? t.importSaving : t.importDropTitle}
          </div>
          <div className="text-xs text-[var(--text-muted)]">{t.importDropHint}</div>
          <input
            ref={inputRef}
            type="file"
            multiple
            accept=".nes,.a26,.bin,.gba,.zip"
            className="hidden"
            onChange={(e) => {
              void processFiles(e.target.files);
              e.target.value = '';
            }}
          />
        </div>

        {errorMsg && (
          <div className="mt-4 rounded-xl border border-[var(--status-warn-border)] bg-[var(--status-warn-bg)] p-3 text-xs text-[var(--status-warn)]">
            <div className="flex items-center gap-2 font-semibold">
              <AlertTriangle className="h-4 w-4 shrink-0" strokeWidth={2} />
              <span>{errorMsg}</span>
            </div>
          </div>
        )}

        {result && result.added > 0 && (
          <div className="mt-4 rounded-xl border border-[var(--status-ok-border)] bg-[var(--status-ok-bg)] p-3 text-xs text-[var(--text-primary)]">
            <div className="flex items-center gap-2 font-semibold text-[var(--status-ok)]">
              <CheckCircle2 className="h-4 w-4 shrink-0" strokeWidth={2} />
              <span className="tabular-nums">
                {t.importAdded(result.added, result.skippedDuplicates, result.invalid, result.failed)}
              </span>
            </div>
          </div>
        )}

        {result && result.added === 0 && !errorMsg && (
          <div className="mt-4 rounded-xl border border-[var(--border-subtle)] bg-[var(--bg-elevated)] p-3 text-xs text-[var(--text-secondary)]">
            <span className="tabular-nums">
              {t.importNoneAdded(result.skippedDuplicates, result.invalid)}
            </span>
          </div>
        )}

        <div className="mt-5 flex items-center justify-between gap-3">
          <span className="text-[11px] text-[var(--text-muted)]">
            {t.importStorageNote} <bdi dir="ltr">IndexedDB</bdi>
          </span>
          <button
            type="button"
            onClick={handleClose}
            disabled={saving}
            className="rounded-lg bg-[var(--bg-elevated)] border border-[var(--border-subtle)] px-4 py-2 text-xs font-semibold text-[var(--text-primary)] hover:bg-[var(--bg-hover)] disabled:opacity-50"
          >
            {t.doneBtn}
          </button>
        </div>
      </div>
    </div>
  );
}
