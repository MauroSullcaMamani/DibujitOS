import { cn } from '../lib/cn';
import type { Item } from '../lib/types';
import { Reveal } from './Reveal';

export function BulletList({
  items,
  className,
  delayBase = 0.12,
}: {
  items: Item[];
  className?: string;
  delayBase?: number;
}) {
  return (
    <div className={cn('relative', className)}>
      <div className="absolute bottom-[10px] left-[4px] top-[10px] w-px bg-ink/12" />
      {items.map((item, i) => (
        <Reveal key={item.label} delay={delayBase + i * 0.07} className="relative pb-[30px] pl-[34px] last:pb-0">
          <span className="absolute left-0 top-[12px] h-[9px] w-[9px] bg-cobalt" />
          <h3 className="font-display text-[30px] font-semibold leading-[1.08] tracking-[-0.02em] text-ink">
            {item.label}
          </h3>
          <p className="pretty mt-[7px] max-w-[600px] text-[24px] leading-[1.42] text-ink-soft">
            {item.body}
          </p>
        </Reveal>
      ))}
    </div>
  );
}
