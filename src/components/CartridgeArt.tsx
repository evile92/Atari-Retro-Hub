import type { GameItem } from '../data/games';

export function AtariEmblem({ className = 'w-7 h-7' }: { className?: string }) {
  return (
    <svg viewBox="0 0 48 48" fill="none" className={className} aria-hidden="true">
      <rect x="21.5" y="7" width="5" height="34" rx="2.5" fill="var(--accent-gold)" />
      <path
        d="M15.5 7h4v14c0 10.5-5.2 18.2-13.5 21.6v-5.3c5.8-2.9 9.5-8.9 9.5-16.3V7z"
        fill="var(--accent)"
      />
      <path
        d="M32.5 7h-4v14c0 10.5 5.2 18.2 13.5 21.6v-5.3c-5.8-2.9-9.5-8.9-9.5-16.3V7z"
        fill="var(--accent)"
      />
    </svg>
  );
}

const LTR_TEXT_STYLE = { direction: 'ltr' as const, unicodeBidi: 'isolate' as const };

function formatCartridgeTitle(rawTitle: string): { lines: string[]; fontSize: number } {
  const title = rawTitle.replace(/\s+/g, ' ').trim();
  if (!title) return { lines: [''], fontSize: 17 };

  if (title.length <= 14) {
    const fontSize =
      title.length <= 7
        ? 17
        : title.length === 8
          ? 15.5
          : title.length === 9
            ? 14
            : title.length === 10
              ? 12.5
              : title.length <= 12
                ? 11
                : 9.5;
    return { lines: [title], fontSize };
  }

  const MAX_LINE = 15;
  const tokens = title.split(' ');
  const lines: string[] = [];
  let current = '';
  let truncated = false;

  for (let i = 0; i < tokens.length; i += 1) {
    const word = tokens[i];
    if (!current) {
      if (word.length <= MAX_LINE) {
        current = word;
      } else {
        if (lines.length === 0) {
          lines.push(word.slice(0, MAX_LINE));
          const rest = word.slice(MAX_LINE);
          if (rest.length <= MAX_LINE) {
            current = rest;
          } else {
            lines.push(`${rest.slice(0, MAX_LINE - 1)}…`);
            truncated = true;
            break;
          }
        } else {
          current = `${word.slice(0, MAX_LINE - 1)}…`;
          truncated = true;
          break;
        }
      }
      continue;
    }

    const candidate = `${current} ${word}`;
    if (candidate.length <= MAX_LINE) {
      current = candidate;
    } else {
      lines.push(current);
      if (lines.length === 2) {
        truncated = true;
        current = '';
        break;
      }
      if (word.length <= MAX_LINE) {
        current = word;
      } else {
        current = `${word.slice(0, MAX_LINE - 1)}…`;
        truncated = true;
        break;
      }
    }
  }

  if (current) {
    lines.push(current);
  }

  if (truncated && lines.length >= 2 && !lines[1].endsWith('…')) {
    const second = lines[1];
    lines[1] =
      second.length >= MAX_LINE
        ? `${second.slice(0, MAX_LINE - 1).trimEnd()}…`
        : `${second}…`;
  }

  const finalLines = lines.slice(0, 2);
  const maxLineLen = Math.max(...finalLines.map((l) => l.length));
  return { lines: finalLines, fontSize: maxLineLen <= 13 ? 9.5 : 8.5 };
}

function SceneGlyph({ scene, accent }: { scene: GameItem['previewScene']; accent: string }) {
  switch (scene) {
    case 'multicart':
      return (
        <g>
          {[0, 1, 2].map((row) =>
            [0, 1, 2, 3].map((col) => {
              const x = 18 + col * 32;
              const y = 78 + row * 20;
              const active =
                (row === 0 && col === 1) ||
                (row === 1 && col === 2) ||
                (row === 2 && col === 0);
              return (
                <g key={`${row}-${col}`}>
                  <rect
                    x={x}
                    y={y}
                    width="26"
                    height="15"
                    rx="2"
                    fill={active ? accent : 'rgba(245,235,214,0.2)'}
                    opacity={active ? 0.96 : 0.72}
                  />
                  <rect
                    x={x + 4}
                    y={y + 4}
                    width="18"
                    height="3"
                    rx="1"
                    fill={active ? 'rgba(20,14,10,0.45)' : 'rgba(245,235,214,0.25)'}
                  />
                </g>
              );
            })
          )}
        </g>
      );
    case 'river':
      return (
        <g>
          <rect x="0" y="72" width="160" height="74" fill="#2b5733" />
          <path d="M52 72 H108 L122 146 H38 Z" fill="#235789" />
          <path d="M74 102 H86 L84 118 H76 Z" fill="#2b5733" />
          <polygon points="80,122 90,136 83,136 83,142 77,142 77,136 70,136" fill={accent} />
        </g>
      );
    case 'jungle':
      return (
        <g>
          <rect x="0" y="72" width="160" height="54" fill="#2d5a34" />
          <rect x="0" y="126" width="160" height="20" fill="#6f4722" />
          <rect x="26" y="76" width="10" height="48" fill="#3f2715" />
          <rect x="122" y="76" width="10" height="48" fill="#3f2715" />
          <circle cx="31" cy="82" r="18" fill="#1f4427" />
          <circle cx="127" cy="82" r="18" fill="#1f4427" />
          <rect x="74" y="102" width="10" height="14" rx="1.5" fill="#65a34e" />
          <circle cx="79" cy="96" r="5" fill="#f5ebd6" />
        </g>
      );
    case 'space':
      return (
        <g>
          <rect x="0" y="72" width="160" height="74" fill="#13100e" />
          {[0, 1].map((r) =>
            [0, 1, 2, 3].map((c) => (
              <g key={`${r}-${c}`} transform={`translate(${24 + c * 31}, ${82 + r * 20})`}>
                <rect x="2" y="0" width="14" height="8" rx="1" fill={r === 0 ? accent : '#f5ebd6'} />
                <rect x="0" y="4" width="18" height="4" fill={r === 0 ? accent : '#f5ebd6'} />
              </g>
            ))
          )}
          <rect x="78" y="116" width="4" height="12" fill="#e6a82e" />
          <polygon points="80,128 94,142 66,142" fill="#4ade80" />
        </g>
      );
    case 'maze':
      return (
        <g>
          <rect x="0" y="72" width="160" height="74" fill="#13100e" />
          <rect x="14" y="80" width="132" height="58" rx="4" fill="none" stroke="#3b6ea5" strokeWidth="4" />
          <path d="M56 109 L68 102 A14 14 0 1 0 68 116 Z" fill={accent} />
          <rect x="86" y="107" width="5" height="5" fill="#f5ebd6" />
          <rect x="102" y="107" width="5" height="5" fill="#f5ebd6" />
          <rect x="118" y="107" width="5" height="5" fill="#f5ebd6" />
        </g>
      );
    case 'racing':
      return (
        <g>
          <rect x="0" y="72" width="160" height="32" fill="#232c33" />
          <circle cx="80" cy="98" r="14" fill={accent} />
          <rect x="0" y="104" width="160" height="42" fill="#3a3228" />
          <polygon points="62,104 98,104 140,146 20,146" fill="#1a1715" />
          <rect x="66" y="124" width="28" height="14" rx="3" fill="#e54b27" />
        </g>
      );
    case 'boxing':
      return (
        <g>
          <rect x="0" y="72" width="160" height="74" fill="#223747" />
          <rect x="18" y="82" width="124" height="54" rx="3" fill="none" stroke="#f5ebd6" strokeWidth="3" />
          <circle cx="62" cy="109" r="11" fill="#f5ebd6" />
          <circle cx="98" cy="109" r="11" fill="#1c1815" />
        </g>
      );
    case 'soccer':
      return (
        <g>
          {/* Night sky & floodlight beams */}
          <rect x="0" y="72" width="160" height="36" fill="#0d1b33" />
          <polygon points="14,76 52,108 26,108" fill="rgba(240,210,120,0.16)" />
          <polygon points="146,76 134,108 108,108" fill="rgba(240,210,120,0.16)" />
          <rect x="8" y="74" width="14" height="6" rx="1" fill="#f8fafc" />
          <rect x="138" y="74" width="14" height="6" rx="1" fill="#f8fafc" />
          {/* Emerald mowed pitch */}
          <rect x="0" y="108" width="160" height="38" fill="#166031" />
          <rect x="0" y="116" width="160" height="9" fill="#1c733b" />
          <rect x="0" y="133" width="160" height="13" fill="#1c733b" />
          {/* Goal line & perspective box */}
          <line x1="0" y1="108" x2="160" y2="108" stroke="#f8fafc" strokeWidth="1.5" />
          <polygon points="34,108 126,108 144,142 16,142" fill="none" stroke="rgba(248,250,252,0.75)" strokeWidth="1.5" />
          {/* Goal frame & net */}
          <rect x="44" y="84" width="72" height="24" fill="rgba(255,255,255,0.08)" stroke="#f8fafc" strokeWidth="2.5" />
          <line x1="62" y1="84" x2="62" y2="108" stroke="rgba(226,232,240,0.35)" strokeWidth="1" />
          <line x1="80" y1="84" x2="80" y2="108" stroke="rgba(226,232,240,0.35)" strokeWidth="1" />
          <line x1="98" y1="84" x2="98" y2="108" stroke="rgba(226,232,240,0.35)" strokeWidth="1" />
          <line x1="44" y1="92" x2="116" y2="92" stroke="rgba(226,232,240,0.35)" strokeWidth="1" />
          <line x1="44" y1="100" x2="116" y2="100" stroke="rgba(226,232,240,0.35)" strokeWidth="1" />
          {/* Penalty spot & crisp football */}
          <ellipse cx="80" cy="133" rx="9" ry="3" fill="rgba(0,0,0,0.35)" />
          <circle cx="80" cy="126" r="8" fill="#f8fafc" stroke="#1e293b" strokeWidth="1.5" />
          <polygon points="80,122 83,125 82,129 78,129 77,125" fill="#1e293b" />
          {/* Aim reticle accent */}
          <circle cx="104" cy="92" r="4" fill="none" stroke={accent} strokeWidth="1.5" />
        </g>
      );
  }
}

export function CartridgeArt({
  game,
  className = '',
}: {
  game: GameItem;
  className?: string;
}) {
  const { palette } = game;
  const clipId = `label-clip-${game.id.replace(/[^a-zA-Z0-9_-]/g, '')}`;
  const sysTag = game.system === 'nes' ? 'NES' : game.system === 'gba' ? 'GBA' : '2600';
  const titleLayout = formatCartridgeTitle(game.title);
  const cleanYear = (game.year || '').trim();
  const cleanMapper = (game.mapper || '').trim();
  const cleanFileSize = (game.fileSize || '').trim();
  const leftBadge =
    cleanYear && cleanYear.toUpperCase() !== sysTag
      ? cleanYear.toUpperCase()
      : cleanMapper && cleanMapper.toUpperCase() !== sysTag
        ? cleanMapper.toUpperCase()
        : cleanFileSize
          ? cleanFileSize.toUpperCase()
          : '';
  const subtitleText = game.isMulticart
    ? `${cleanMapper ? cleanMapper.toUpperCase() : 'MULTICART'} • ${sysTag}`
    : leftBadge
      ? `${leftBadge} • ${sysTag}`
      : sysTag;

  return (
    <div
      dir="ltr"
      className={`relative w-full select-none ${className}`}
      style={{
        aspectRatio: '200 / 228',
        filter: 'drop-shadow(0 8px 10px rgba(0,0,0,0.34))',
      }}
    >
      <svg
        viewBox="0 0 200 228"
        style={{ direction: 'ltr' }}
        className="block h-full w-full"
        role="img"
        aria-label={game.title}
      >
        <defs>
          <clipPath id={clipId}>
            <rect x="24" y="34" width="152" height="138" rx="4" />
          </clipPath>
        </defs>

        {/* Bottom PCB connector housing (darker recessed plastic) */}
        <rect x="20" y="196" width="160" height="24" rx="4" fill="#1d1814" />
        {/* Metallic gold PCB edge connector pins peeking out */}
        {[0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11].map((i) => (
          <rect
            key={i}
            x={32 + i * 11.5}
            y={212}
            width="6.5"
            height="10"
            rx="1"
            fill={i % 2 === 0 ? '#e6a82e' : '#c98e20'}
          />
        ))}
        {/* Connector lip shadow */}
        <rect x="24" y="196" width="152" height="6" fill="rgba(0,0,0,0.45)" />

        {/* Molded physical outer plastic cartridge shell with authentic side notches */}
        <path
          d="M16 6
             H184
             A10 10 0 0 1 194 16
             V132
             L187 137
             V188
             H192
             V199
             A7 7 0 0 1 185 206
             H15
             A7 7 0 0 1 8 199
             V188
             H13
             V137
             L6 132
             V16
             A10 10 0 0 1 16 6
             Z"
          fill={palette.shellColor}
          stroke={palette.shellDark}
          strokeWidth="2.5"
          strokeLinejoin="round"
        />

        {/* Top molded bevel highlight */}
        <rect x="14" y="8" width="172" height="6" rx="3" fill="rgba(255,248,234,0.18)" />

        {/* Molded top grip grooves (classic Famicom / Atari cartridge ribs) */}
        {[0, 1, 2, 3].map((i) => (
          <g key={i}>
            <rect
              x="24"
              y={14 + i * 4.5}
              width="152"
              height="2"
              rx="1"
              fill={palette.shellDark}
              opacity="0.88"
            />
            <rect
              x="24"
              y={16 + i * 4.5}
              width="152"
              height="0.8"
              rx="0.4"
              fill="rgba(255,248,234,0.14)"
            />
          </g>
        ))}

        {/* Side vertical molding ribs */}
        <rect x="11" y="34" width="6" height="94" rx="2" fill={palette.shellDark} opacity="0.42" />
        <rect x="183" y="34" width="6" height="94" rx="2" fill={palette.shellDark} opacity="0.42" />

        {/* Recessed plastic frame around paper sticker */}
        <rect x="20" y="30" width="160" height="146" rx="6" fill={palette.shellDark} opacity="0.85" />
        <rect
          x="23"
          y="33"
          width="154"
          height="140"
          rx="5"
          fill="#f5ebd6"
          opacity="0.92"
        />

        {/* Printed retro cartridge sticker inside ivory border */}
        <g clipPath={`url(#${clipId})`}>
          <g transform="translate(24, 34) scale(0.95, 0.945)">
            <rect x="0" y="0" width="160" height="146" fill={palette.bodyBg} />
            {/* Dark header panel */}
            <rect x="0" y="0" width="160" height="66" fill={palette.topBg} />
            {/* Signature 3-band Atari sunset stripe */}
            <rect x="0" y="65" width="160" height="3" fill="#e54b27" />
            <rect x="0" y="68" width="160" height="3" fill={palette.accent} />
            <rect x="0" y="71" width="160" height="2" fill="#c2591a" />

            {/* Publisher text */}
            <text
              x="80"
              y="18"
              textAnchor="middle"
              fill={palette.label}
              opacity="0.86"
              fontSize="7.5"
              fontWeight="700"
              fontFamily="Space Grotesk, sans-serif"
              letterSpacing="1.1"
              style={LTR_TEXT_STYLE}
            >
              {game.publisher.toUpperCase()}
            </text>

            {/* Main LTR-locked pixel title */}
            {titleLayout.lines.length === 1 ? (
              <text
                x="80"
                y="42"
                textAnchor="middle"
                fill={palette.text}
                fontSize={titleLayout.fontSize}
                fontWeight="700"
                fontFamily="Silkscreen, Space Grotesk, monospace"
                style={LTR_TEXT_STYLE}
              >
                {titleLayout.lines[0]}
              </text>
            ) : (
              <text
                x="80"
                y="33"
                textAnchor="middle"
                fill={palette.text}
                fontSize={titleLayout.fontSize}
                fontWeight="700"
                fontFamily="Silkscreen, Space Grotesk, monospace"
                style={LTR_TEXT_STYLE}
              >
                <tspan x="80" dy="0">
                  {titleLayout.lines[0]}
                </tspan>
                <tspan x="80" dy="11.5">
                  {titleLayout.lines[1]}
                </tspan>
              </text>
            )}

            {/* Subtitle / Mapper badge */}
            <text
              x="80"
              y="57"
              textAnchor="middle"
              fill={palette.accent}
              fontSize="7.5"
              fontWeight="700"
              fontFamily="Space Grotesk, monospace"
              letterSpacing="0.8"
              style={LTR_TEXT_STYLE}
            >
              {subtitleText}
            </text>

            {/* Retro centerpiece illustration */}
            <SceneGlyph scene={game.previewScene} accent={palette.accent} />
          </g>
        </g>

        {/* Bottom subtle embossed plastic bar & insert arrow triangle */}
        <rect x="38" y="182" width="124" height="10" rx="2" fill={palette.shellDark} opacity="0.45" />
        <text
          x="100"
          y="189.5"
          textAnchor="middle"
          fill="rgba(255,248,234,0.42)"
          fontSize="5.8"
          fontWeight="700"
          fontFamily="Space Grotesk, sans-serif"
          letterSpacing="1.2"
          style={LTR_TEXT_STYLE}
        >
          VIDEO GAME CARTRIDGE
        </text>
        <polygon points="100,203 94,195 106,195" fill="rgba(255,248,234,0.34)" />

        {/* Subtle glossy diagonal plastic highlight */}
        <path
          d="M26 35 H78 L26 112 Z"
          fill="rgba(255,255,255,0.06)"
          pointerEvents="none"
        />
      </svg>
    </div>
  );
}

export function CrtPreviewScreen({
  game,
  scanlines = true,
  className = '',
  onClick,
}: {
  game: GameItem;
  scanlines?: boolean;
  className?: string;
  onClick?: () => void;
}) {
  const interactive = Boolean(onClick);
  return (
    <div
      dir="ltr"
      onClick={onClick}
      role={interactive ? 'button' : undefined}
      tabIndex={interactive ? 0 : undefined}
      onKeyDown={
        interactive
          ? (e) => {
              if (e.key === 'Enter' || e.key === ' ') {
                e.preventDefault();
                onClick?.();
              }
            }
          : undefined
      }
      title={interactive ? `تشغيل ${game.title}` : undefined}
      className={`group relative w-full select-none ${
        interactive ? 'cursor-pointer focus:outline-none focus-visible:ring-2 focus-visible:ring-[var(--accent-gold)] rounded-xl' : ''
      } ${className}`}
    >
      {/* Telescoping rabbit-ear chrome antennas */}
      <div className="relative mx-auto w-28 h-8 -mb-1" aria-hidden="true">
        <svg viewBox="0 0 120 34" className="block w-full h-full overflow-visible">
          {/* Left antenna rod */}
          <line x1="56" y1="30" x2="18" y2="5" stroke="#8a7e72" strokeWidth="2.4" strokeLinecap="round" />
          <line x1="56" y1="30" x2="18" y2="5" stroke="#d9cfc1" strokeWidth="0.9" strokeLinecap="round" />
          <circle cx="17" cy="4.5" r="2.8" fill="#c7b8a3" stroke="#5c4b3c" strokeWidth="0.8" />
          {/* Right antenna rod */}
          <line x1="64" y1="30" x2="102" y2="5" stroke="#8a7e72" strokeWidth="2.4" strokeLinecap="round" />
          <line x1="64" y1="30" x2="102" y2="5" stroke="#d9cfc1" strokeWidth="0.9" strokeLinecap="round" />
          <circle cx="103" cy="4.5" r="2.8" fill="#c7b8a3" stroke="#5c4b3c" strokeWidth="0.8" />
          {/* Antenna mount base */}
          <path d="M44 34 A16 8 0 0 1 76 34 Z" fill="#2c231c" stroke="#18120e" strokeWidth="1.2" />
        </svg>
      </div>

      {/* Vintage 1980s woodgrain CRT cabinet */}
      <div
        className="relative rounded-[14px] border-[3px] border-[#362012] p-2 sm:p-2.5"
        style={{
          background:
            'repeating-linear-gradient(to bottom, #633c22 0px, #59341d 3px, #4e2d18 6px, #5f3920 9px)',
          boxShadow:
            'inset 0 2px 0 rgba(255,228,196,0.22), inset 0 -3px 0 rgba(20,10,4,0.45), 0 8px 16px rgba(0,0,0,0.34)',
        }}
      >
        {/* Two-zone front face */}
        <div className="flex items-stretch gap-2 rounded-[9px] border-2 border-[#2a1a10] bg-[#1e1814] p-2">
          {/* Left: Recessed curved CRT glass screen */}
          <div className="relative flex-1 min-w-0 rounded-[10px] border-2 border-[#120e0b] bg-[#0b0907] p-1">
            <div
              className="relative overflow-hidden rounded-[12px] border border-[#3a3027] bg-[#0e0b09]"
              style={{ aspectRatio: '4 / 3' }}
            >
              <svg
                viewBox="0 0 160 120"
                style={{ direction: 'ltr' }}
                className="w-full h-full block transition-transform duration-200 group-hover:scale-[1.02]"
                preserveAspectRatio="xMidYMid slice"
              >
                <g transform="translate(0, -50)">
                  <SceneGlyph scene={game.previewScene} accent={game.palette.accent} />
                </g>
                {/* Vintage HUD bar */}
                <rect x="0" y="0" width="160" height="17" fill="rgba(16,12,8,0.72)" />
                <text
                  x="8"
                  y="11.5"
                  fill="#f5ebd6"
                  fontSize="7"
                  fontWeight="700"
                  fontFamily="Silkscreen, monospace"
                  style={LTR_TEXT_STYLE}
                >
                  {game.isMulticart ? 'MENU READY' : '1UP 00420'}
                </text>
                <text
                  x="152"
                  y="11.5"
                  textAnchor="end"
                  fill="#e6a82e"
                  fontSize="7"
                  fontWeight="700"
                  fontFamily="Silkscreen, monospace"
                  style={LTR_TEXT_STYLE}
                >
                  {game.system === 'nes' ? 'NES' : game.system === 'gba' ? 'GBA' : '2600'}
                </text>
              </svg>
              {scanlines && <div className="crt-scanlines absolute inset-0" />}
              {/* Curved glass sheen reflection */}
              <div
                className="pointer-events-none absolute inset-0 rounded-[12px]"
                style={{
                  background:
                    'radial-gradient(ellipse at 22% 14%, rgba(255,248,234,0.16) 0%, rgba(255,248,234,0.03) 34%, transparent 62%)',
                }}
              />
            </div>
          </div>

          {/* Right: Retro control strip (knobs, speaker vents, CH 03, power LED) */}
          <div className="flex w-11 sm:w-12 shrink-0 flex-col items-center justify-between rounded-[6px] border border-[#3a3027] bg-gradient-to-b from-[#2f2720] to-[#201a15] py-2 px-1">
            {/* VHF & UHF rotary dials */}
            <div className="flex flex-col items-center gap-2">
              <div className="flex flex-col items-center">
                <div
                  className="relative h-6 w-6 rounded-full border-2 border-[#120e0b] bg-[#3f352d]"
                  style={{
                    boxShadow: 'inset 0 1px 0 rgba(255,248,234,0.2), 0 1px 2px rgba(0,0,0,0.6)',
                  }}
                >
                  <div className="absolute top-1 left-1/2 h-2 w-[2px] -translate-x-1/2 -rotate-30 rounded-full bg-[#e6a82e]" />
                </div>
                <span className="mt-0.5 font-pixel text-[5.5px] tracking-wider text-[#b7a68e]">
                  <bdi dir="ltr">VHF</bdi>
                </span>
              </div>

              <div className="flex flex-col items-center">
                <div
                  className="relative h-5 w-5 rounded-full border-2 border-[#120e0b] bg-[#3a3129]"
                  style={{
                    boxShadow: 'inset 0 1px 0 rgba(255,248,234,0.18), 0 1px 2px rgba(0,0,0,0.6)',
                  }}
                >
                  <div className="absolute top-0.5 left-1/2 h-1.5 w-[2px] -translate-x-1/2 rotate-45 rounded-full bg-[#d6c7b2]" />
                </div>
                <span className="mt-0.5 font-pixel text-[5.5px] tracking-wider text-[#9c8c76]">
                  <bdi dir="ltr">UHF</bdi>
                </span>
              </div>
            </div>

            {/* Channel badge */}
            <div className="rounded-[2px] border border-[#120e0b] bg-[#0e0b09] px-1 py-0.5 font-pixel text-[6px] text-[#e6a82e]">
              <bdi dir="ltr">CH03</bdi>
            </div>

            {/* Speaker grille vents */}
            <div className="flex w-full flex-col gap-[3px] px-0.5" aria-hidden="true">
              {[0, 1, 2, 3, 4].map((slot) => (
                <div
                  key={slot}
                  className="h-[2px] w-full rounded-full bg-[#0e0b09]"
                  style={{ boxShadow: '0 0.5px 0 rgba(255,248,234,0.08)' }}
                />
              ))}
            </div>

            {/* Power LED indicator */}
            <div className="flex items-center gap-1">
              <span
                className="h-2 w-2 rounded-full bg-[#e54b27]"
                style={{ boxShadow: '0 0 6px rgba(229,75,39,0.85)' }}
                aria-hidden="true"
              />
              <span className="font-pixel text-[5px] text-[#a6967f]">
                <bdi dir="ltr">PWR</bdi>
              </span>
            </div>
          </div>
        </div>

        {/* Lower subtle brand strip */}
        <div className="mt-1.5 flex items-center justify-between px-2">
          <span className="font-pixel text-[6.5px] tracking-widest text-[#e6c79c]/75">
            <bdi dir="ltr">RETROVISION 80</bdi>
          </span>
          <div className="h-[2px] w-10 rounded-full bg-gradient-to-r from-[#e54b27] via-[#e6a82e] to-[#c2591a]" />
        </div>
      </div>

      {/* Molded vintage TV feet */}
      <div className="flex items-center justify-between px-7" aria-hidden="true">
        <div className="h-2 w-7 rounded-b-md border-x border-b border-[#18120e] bg-[#2a1f18]" />
        <div className="h-2 w-7 rounded-b-md border-x border-b border-[#18120e] bg-[#2a1f18]" />
      </div>
    </div>
  );
}

export function MiniScreenThumb({
  game,
  scanlines = true,
  onClick,
}: {
  game: GameItem;
  scanlines?: boolean;
  onClick?: () => void;
}) {
  const sysTag = game.system === 'nes' ? 'NES' : game.system === 'gba' ? 'GBA' : '2600';
  const inner = (
    <div
      dir="ltr"
      className="relative h-16 w-16 shrink-0 overflow-hidden rounded-xl border border-[#3a3027] bg-[#0e0b09]"
    >
      <svg
        viewBox="0 0 160 120"
        style={{ direction: 'ltr' }}
        className="block h-full w-full"
        preserveAspectRatio="xMidYMid slice"
        aria-hidden="true"
      >
        <g transform="translate(0, -50)">
          <SceneGlyph scene={game.previewScene} accent={game.palette.accent} />
        </g>
        <rect x="0" y="0" width="160" height="24" fill="rgba(16,12,8,0.8)" />
        <text
          x="10"
          y="16"
          fill="#f5ebd6"
          fontSize="11"
          fontWeight="700"
          fontFamily="Silkscreen, monospace"
          style={LTR_TEXT_STYLE}
        >
          MENU
        </text>
        <text
          x="150"
          y="16"
          textAnchor="end"
          fill="#e6a82e"
          fontSize="11"
          fontWeight="700"
          fontFamily="Silkscreen, monospace"
          style={LTR_TEXT_STYLE}
        >
          {sysTag}
        </text>
      </svg>
      {scanlines && <div className="crt-scanlines absolute inset-0" />}
    </div>
  );

  if (onClick) {
    return (
      <button
        type="button"
        onClick={onClick}
        aria-label={game.title}
        className="shrink-0 rounded-xl focus:outline-none focus-visible:ring-2 focus-visible:ring-[var(--accent-gold)] active:scale-95 transition-transform"
      >
        {inner}
      </button>
    );
  }

  return inner;
}
