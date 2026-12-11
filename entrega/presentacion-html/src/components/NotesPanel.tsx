import { motion } from 'motion/react';
import { IconClose, IconNotes } from './Icons';

export function NotesPanel({
  title,
  notes,
  index,
  total,
  onClose,
}: {
  title: string;
  notes: string;
  index: number;
  total: number;
  onClose: () => void;
}) {
  return (
    <motion.aside
      className="notes-panel fixed bottom-[64px] right-[14px] z-[55] flex max-h-[58vh] w-[min(540px,calc(100vw-28px))] flex-col border border-ink/12 bg-paper shadow-[0_24px_70px_rgba(17,22,28,0.18)] md:right-[20px]"
      initial={{ opacity: 0, y: 18 }}
      animate={{ opacity: 1, y: 0 }}
      exit={{ opacity: 0, y: 18 }}
      transition={{ duration: 0.22, ease: [0.16, 1, 0.3, 1] }}
      role="dialog"
      aria-label="Notas del presentador"
    >
      <div className="flex items-start justify-between border-b border-ink/10 p-[16px]">
        <div className="flex gap-[10px]">
          <span className="mt-[2px] flex h-[26px] w-[26px] items-center justify-center rounded-full bg-cobalt-soft text-cobalt">
            <IconNotes size={14} />
          </span>
          <div>
            <p className="font-mono text-[9px] uppercase tracking-[0.2em] text-muted">
              Notas del presentador
            </p>
            <h3 className="mt-[3px] font-display text-[20px] font-semibold leading-tight tracking-[-0.02em] text-ink">
              {title}
            </h3>
          </div>
        </div>
        <button
          type="button"
          className="control-button h-[30px] w-[30px]"
          onClick={onClose}
          title="Cerrar notas (N)"
          aria-label="Cerrar notas del presentador"
        >
          <IconClose size={16} />
        </button>
      </div>

      <div className="notes-scroll overflow-y-auto px-[18px] py-[16px]">
        {notes ? (
          <p className="whitespace-pre-line text-[16px] leading-[1.55] text-ink-soft">{notes}</p>
        ) : (
          <p className="text-[15px] leading-[1.5] text-muted">Sin notas para esta diapositiva.</p>
        )}
      </div>

      <div className="flex items-center justify-between border-t border-ink/10 px-[16px] py-[10px] font-mono text-[9px] uppercase tracking-[0.16em] text-muted">
        <span>
          {String(index + 1).padStart(2, '0')} / {String(total).padStart(2, '0')}
        </span>
        <span>N para cerrar</span>
      </div>
    </motion.aside>
  );
}
