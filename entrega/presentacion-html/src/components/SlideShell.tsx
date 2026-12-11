import type { ReactNode } from 'react';
import { content } from '../lib/content';
import { cn } from '../lib/cn';
import { Atmosphere } from './Atmosphere';

function ProgressRail({ index, total }: { index: number; total: number }) {
  return (
    <div
      aria-hidden
      className="pointer-events-none absolute bottom-[158px] left-[38px] top-[258px] w-px bg-ink/10"
    >
      {Array.from({ length: total }).map((_, i) => {
        const active = i === index;
        return (
          <span
            key={i}
            className={cn(
              'absolute -left-[3px] h-px w-[7px]',
              active ? 'bg-cobalt' : 'bg-ink/20',
            )}
            style={{ top: `${(i / (total - 1)) * 100}%` }}
          />
        );
      })}
    </div>
  );
}

export function SlideShell({
  index,
  total,
  title,
  subtitle,
  children,
  className,
}: {
  index: number;
  total: number;
  title: string;
  subtitle?: string;
  children: ReactNode;
  className?: string;
}) {
  return (
    <div className={cn('relative h-full w-full overflow-hidden bg-canvas text-ink', className)}>
      <Atmosphere />
      <div className="pointer-events-none absolute inset-[24px] border border-ink/[0.08]" />

      <div className="relative z-10 flex h-full flex-col px-[96px] pb-[48px] pt-[58px]">
        <header className="flex items-center justify-between border-b border-ink/10 pb-[16px] font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <div className="flex items-center gap-[10px] text-ink">
            <span className="h-[7px] w-[7px] bg-cobalt" />
            <span>{content.slides[0].title}</span>
          </div>
          <span>{content.meta.topLeft}</span>
        </header>

        <div className="mt-[42px] shrink-0">
          <h2 className="balance max-w-[1660px] font-display text-[86px] font-bold leading-[0.92] tracking-[-0.045em] text-ink">
            {title}
          </h2>
          {subtitle ? (
            <p className="pretty mt-[14px] max-w-[1320px] text-[28px] leading-[1.32] text-ink-soft">
              {subtitle}
            </p>
          ) : null}
        </div>

        <div className="mt-[34px] flex min-h-0 flex-1 flex-col">{children}</div>

        <footer className="mt-[20px] flex items-center justify-between border-t border-ink/10 pt-[14px] font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <span>{content.meta.location}</span>
          <span className="h-[6px] w-[6px] bg-cobalt/70" />
        </footer>
      </div>

      <ProgressRail index={index} total={total} />
    </div>
  );
}
