export function Atmosphere() {
  return (
    <div aria-hidden className="pointer-events-none absolute inset-0 overflow-hidden">
      <div className="absolute inset-0 bg-[radial-gradient(ellipse_at_82%_10%,rgba(54,82,127,0.11),transparent_55%),radial-gradient(ellipse_at_10%_92%,rgba(217,242,154,0.26),transparent_48%)]" />
      <div className="grid-lines absolute inset-0 opacity-70" />
      <div className="grain absolute inset-0 opacity-[0.028]" />
      <div className="absolute -right-[250px] top-1/2 h-[920px] w-[920px] -translate-y-1/2 rounded-full border border-ink/[0.055]" />
      <div className="absolute -right-[150px] top-1/2 h-[720px] w-[720px] -translate-y-1/2 rounded-full border border-ink/[0.045]" />
      <div className="absolute right-[40px] top-[80px] h-[420px] w-[420px] rounded-full bg-cobalt/[0.07] blur-[120px]" />
    </div>
  );
}

export function KernelRing({ className = '' }: { className?: string }) {
  return (
    <div aria-hidden className={`absolute ${className}`}>
      <div className="absolute inset-0 rounded-full border border-cobalt/20" />
      <div className="absolute inset-[64px] rounded-full border border-ink/[0.08]" />
      <div className="absolute inset-[128px] rounded-full border border-dashed border-cobalt/25" />
      <div className="spin-slow absolute inset-0 rounded-full border border-transparent border-r-cobalt/20 border-t-cobalt/70" />
      <div className="absolute left-1/2 top-1/2 h-[10px] w-[10px] -translate-x-1/2 -translate-y-1/2 rounded-full bg-cobalt shadow-[0_0_0_9px_rgba(54,82,127,0.10)]" />
      {Array.from({ length: 16 }).map((_, i) => (
        <span
          key={i}
          className="absolute left-1/2 top-1/2 h-px w-[16px] bg-ink/15"
          style={{
            transform: `rotate(${i * 22.5}deg) translateX(310px)`,
            transformOrigin: '0 0',
          }}
        />
      ))}
    </div>
  );
}
