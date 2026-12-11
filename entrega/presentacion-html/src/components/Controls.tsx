import { cn } from '../lib/cn';
import {
  IconChevronLeft,
  IconChevronRight,
  IconExpand,
  IconGrid,
  IconNotes,
} from './Icons';

export function Controls({
  index,
  total,
  notesOpen,
  isFullscreen,
  onPrev,
  onNext,
  onOverview,
  onNotes,
  onFullscreen,
}: {
  index: number;
  total: number;
  notesOpen: boolean;
  isFullscreen: boolean;
  onPrev: () => void;
  onNext: () => void;
  onOverview: () => void;
  onNotes: () => void;
  onFullscreen: () => void;
}) {
  return (
    <>
      <div className="deck-progress fixed bottom-0 left-0 right-0 z-40 h-[2px] bg-ink/10">
        <div
          className="h-full bg-cobalt transition-[width] duration-500 ease-out"
          style={{ width: `${((index + 1) / total) * 100}%` }}
        />
      </div>

      <div className="deck-hint fixed bottom-[24px] left-[24px] z-40 hidden items-center gap-[7px] font-mono text-[10px] uppercase tracking-[0.14em] text-muted xl:flex">
        <span className="kbd">←</span>
        <span className="kbd">→</span>
        <span>navegar</span>
        <span className="mx-[3px] h-[12px] w-px bg-ink/10" />
        <span className="kbd">O</span>
        <span>índice</span>
        <span className="kbd">N</span>
        <span>notas</span>
        <span className="kbd">F</span>
        <span>pantalla completa</span>
      </div>

      <div className="deck-controls fixed bottom-[14px] left-1/2 z-50 flex -translate-x-1/2 items-center gap-[2px] rounded-full border border-ink/10 bg-paper/92 p-[5px] shadow-[0_10px_30px_rgba(17,22,28,0.13)] backdrop-blur-md md:bottom-[18px]">
        <span className="tnum px-[9px] font-mono text-[10px] tracking-[0.12em] text-muted">
          {String(index + 1).padStart(2, '0')}
          <span className="px-[3px] text-ink/25">/</span>
          {String(total).padStart(2, '0')}
        </span>
        <span className="mx-[3px] h-[18px] w-px bg-ink/10" />
        <button type="button" className="control-button" onClick={onPrev} title="Anterior" aria-label="Diapositiva anterior">
          <IconChevronLeft />
        </button>
        <button type="button" className="control-button" onClick={onNext} title="Siguiente" aria-label="Diapositiva siguiente">
          <IconChevronRight />
        </button>
        <span className="mx-[3px] h-[18px] w-px bg-ink/10" />
        <button
          type="button"
          className={cn('control-button')}
          data-active={notesOpen}
          onClick={onNotes}
          title="Notas del presentador (N)"
          aria-label="Mostrar notas del presentador"
          aria-pressed={notesOpen}
        >
          <IconNotes />
        </button>
        <button type="button" className="control-button" onClick={onOverview} title="Índice (O)" aria-label="Abrir índice de diapositivas">
          <IconGrid />
        </button>
        <button
          type="button"
          className="control-button"
          data-active={isFullscreen}
          onClick={onFullscreen}
          title="Pantalla completa (F)"
          aria-label="Alternar pantalla completa"
          aria-pressed={isFullscreen}
        >
          <IconExpand />
        </button>
      </div>
    </>
  );
}
