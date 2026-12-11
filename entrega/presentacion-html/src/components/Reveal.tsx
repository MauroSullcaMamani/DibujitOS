import type { CSSProperties, ReactNode } from 'react';
import { cn } from '../lib/cn';

export function Reveal({
  children,
  delay = 0,
  className,
}: {
  children: ReactNode;
  delay?: number;
  className?: string;
}) {
  return (
    <div
      className={cn('reveal', className)}
      style={{ '--delay': `${delay}s` } as CSSProperties}
    >
      {children}
    </div>
  );
}
