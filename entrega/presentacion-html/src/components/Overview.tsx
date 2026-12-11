import { motion } from 'motion/react';
import { IconClose } from './Icons';

export function Overview({
  slides,
  current,
  onSelect,
  onClose,
}: {
  slides: Array<{ title: string }>;
  current: number;
  onSelect: (index: number) => void;
  onClose: () => void;
}) {
  return (
    <motion.div
      className="overview fixed inset-0 z-[60] bg-canvas/95 backdrop-blur-xl"
      initial={{ opacity: 0 }}
      animate={{ opacity: 1 }}
      exit={{ opacity: 0 }}
      transition={{ duration: 0.22 }}
      role="dialog"
      aria-modal="true"
      aria-label="Índice de diapositivas"
      onClick={onClose}
    >
      <div
        className="mx-auto flex h-full max-w-[1500px] flex-col px-[24px] py-[22px] md:px-[40px] md:py-[30px]"
        onClick={(event) => event.stopPropagation()}
      >
        <div className="flex items-end justify-between border-b border-ink/10 pb-[16px]">
          <div>
            <p className="font-mono text-[10px] uppercase tracking-[0.2em] text-muted">DibujitOS</p>
            <h2 className="mt-[4px] font-display text-[48px] font-bold leading-none tracking-[-0.04em] text-ink">
              Índice
            </h2>
          </div>
          <button
            type="button"
            className="control-button h-[38px] w-[38px]"
            onClick={onClose}
            title="Cerrar índice (Esc)"
            aria-label="Cerrar índice"
          >
            <IconClose />
          </button>
        </div>

        <div className="notes-scroll mt-[20px] grid flex-1 auto-rows-[minmax(112px,auto)] grid-cols-2 gap-[10px] overflow-y-auto pb-[20px] sm:grid-cols-3 lg:grid-cols-4 xl:grid-cols-5">
          {slides.map((slide, index) => (
            <button
              key={slide.title}
              type="button"
              onClick={() => onSelect(index)}
              className="group relative flex min-h-[112px] flex-col justify-between border border-ink/10 bg-paper p-[14px] text-left transition-colors duration-150 hover:border-cobalt/50 hover:bg-cobalt-soft/45"
              aria-current={index === current ? 'true' : undefined}
            >
              <span className="flex items-center justify-between font-mono text-[10px] uppercase tracking-[0.16em] text-muted">
                <span>{String(index + 1).padStart(2, '0')}</span>
                <span
                  className={
                    index === current
                      ? 'h-[6px] w-[6px] bg-cobalt'
                      : 'h-[6px] w-[6px] bg-ink/15 transition-colors group-hover:bg-cobalt/60'
                  }
                />
              </span>
              <span className="mt-[18px] font-display text-[20px] font-semibold leading-[1.05] tracking-[-0.02em] text-ink">
                {slide.title}
              </span>
            </button>
          ))}
        </div>
      </div>
    </motion.div>
  );
}
