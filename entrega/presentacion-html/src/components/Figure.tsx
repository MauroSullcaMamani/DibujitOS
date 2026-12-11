import { figures } from '../assets';
import { cn } from '../lib/cn';
import type { FigureData } from '../lib/types';

function CornerMarks() {
  return (
    <div aria-hidden className="pointer-events-none absolute inset-[8px]">
      <span className="absolute left-0 top-0 h-3 w-3 border-l border-t border-cobalt/40" />
      <span className="absolute right-0 top-0 h-3 w-3 border-r border-t border-cobalt/40" />
      <span className="absolute bottom-0 left-0 h-3 w-3 border-b border-l border-cobalt/40" />
      <span className="absolute bottom-0 right-0 h-3 w-3 border-b border-r border-cobalt/40" />
    </div>
  );
}

export function Figure({
  figure,
  className,
  imageClassName,
  maxHeight = 560,
}: {
  figure: FigureData;
  className?: string;
  imageClassName?: string;
  maxHeight?: number;
}) {
  const src = figures[figure.key];
  const terminal = figure.variant === 'terminal';

  return (
    <figure className={cn('flex min-h-0 flex-col', className)}>
      {terminal ? (
        <div className="terminal-card overflow-hidden">
          <div className="flex items-center gap-[7px] border-b border-white/10 px-[16px] py-[11px]">
            <span className="h-[7px] w-[7px] rounded-full bg-coral/90" />
            <span className="h-[7px] w-[7px] rounded-full bg-lime/80" />
            <span className="h-[7px] w-[7px] rounded-full bg-white/25" />
            <span className="ml-[10px] font-mono text-[10px] uppercase tracking-[0.22em] text-white/35">
              COM1
            </span>
          </div>
          <div className="scanlines relative bg-[#070b10]">
            <img
              src={src}
              alt={figure.alt}
              draggable={false}
              decoding="async"
              className={cn('block w-full object-contain', imageClassName)}
              style={{ maxHeight }}
            />
          </div>
        </div>
      ) : (
        <div className="paper-card relative overflow-hidden bg-white p-[14px]">
          <img
            src={src}
            alt={figure.alt}
            draggable={false}
            decoding="async"
            className={cn('block w-full object-contain', imageClassName)}
            style={{ maxHeight }}
          />
          <CornerMarks />
        </div>
      )}
      <figcaption className="mt-[13px] max-w-[980px] font-mono text-[15px] leading-[1.5] tracking-[0.02em] text-muted">
        {figure.caption}
      </figcaption>
    </figure>
  );
}
