import { Fragment, type ComponentType } from 'react';
import { Atmosphere, KernelRing } from './components/Atmosphere';
import { BulletList } from './components/BulletList';
import { Figure } from './components/Figure';
import { IconArrowRight } from './components/Icons';
import { Reveal } from './components/Reveal';
import { SlideShell } from './components/SlideShell';
import { content } from './lib/content';
import { cn } from './lib/cn';
import type { Item, Stat, TableData } from './lib/types';

const TOTAL = content.slides.length;

/* ============================================================
   SHARED PIECES
   ============================================================ */

function PolicyTable({ table }: { table: TableData }) {
  return (
    <div className="overflow-hidden border-y border-ink/15">
      <table className="w-full border-collapse text-left">
        <thead>
          <tr className="border-b border-ink/15 font-mono text-[11px] uppercase tracking-[0.16em] text-muted">
            {table.headers.map((header) => (
              <th key={header} className="py-[15px] pr-[28px] font-normal last:pr-0">
                {header}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {table.rows.map((row) => (
            <tr key={row[0]} className="border-b border-ink/10 last:border-0">
              {row.map((cell, cellIndex) => (
                <td
                  key={`${row[0]}-${cellIndex}`}
                  className={cn(
                    'py-[21px] pr-[28px] align-middle last:pr-0',
                    cellIndex === 0
                      ? 'font-display text-[31px] font-semibold tracking-[-0.025em] text-ink'
                      : 'text-[23px] leading-[1.3] text-ink-soft',
                  )}
                >
                  {cell}
                </td>
              ))}
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function ValidationTable({ table }: { table: TableData }) {
  return (
    <div className="overflow-hidden border-y border-ink/15">
      <table className="w-full border-collapse text-left">
        <thead>
          <tr className="border-b border-ink/15 font-mono text-[11px] uppercase tracking-[0.16em] text-muted">
            {table.headers.map((header) => (
              <th key={header} className="py-[15px] pr-[24px] font-normal last:pr-0">
                {header}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {table.rows.map((row) => (
            <tr key={`${row[0]}-${row[1]}-${row[3]}`} className="border-b border-ink/10 last:border-0">
              <td className="py-[18px] pr-[24px] font-display text-[27px] font-semibold tracking-[-0.02em] text-ink">
                {row[0]}
              </td>
              <td className="tnum py-[18px] pr-[24px] font-mono text-[21px] text-ink-soft">{row[1]}</td>
              <td className="py-[18px] pr-[24px]">
                <span className="inline-flex items-center gap-[8px] bg-lime/55 px-[11px] py-[4px] font-mono text-[12px] uppercase tracking-[0.14em] text-ink">
                  <span className="h-[6px] w-[6px] bg-sage" />
                  {row[2]}
                </span>
              </td>
              <td className="py-[18px] font-mono text-[18px] text-cobalt">{row[3]}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function MemoryGrid() {
  return (
    <div
      aria-hidden
      className="pointer-events-none absolute inset-x-0 top-1/2 grid h-[430px] w-full -translate-y-1/2 grid-cols-8 grid-rows-4 gap-[7px] opacity-55"
    >
      {Array.from({ length: 32 }).map((_, i) => (
        <span
          key={i}
          className={cn(
            'border border-ink/10',
            i === 11 ? 'border-cobalt/40 bg-cobalt/12' : 'bg-white/30',
          )}
        />
      ))}
    </div>
  );
}

function StatBlock({ stat, index }: { stat: Stat; index: number }) {
  return (
    <div className="border-t border-ink/15 pt-[15px]">
      <div
        className={cn(
          'tnum font-display text-[148px] font-bold leading-[0.78] tracking-[-0.075em]',
          index === 0 ? 'text-cobalt' : 'text-coral',
        )}
      >
        {stat.value}
      </div>
      <p className="mt-[14px] max-w-[360px] text-[22px] leading-[1.35] text-ink-soft">
        {stat.label}
      </p>
    </div>
  );
}

function ExperimentList({ items }: { items: Item[] }) {
  return (
    <div className="relative">
      <div className="absolute bottom-[8px] left-[4px] top-[8px] w-px bg-ink/12" />
      {items.map((item, i) => (
        <Reveal
          key={item.label}
          delay={0.12 + i * 0.07}
          className="relative pb-[34px] pl-[34px] last:pb-0"
        >
          <span className="absolute left-0 top-[11px] h-[9px] w-[9px] bg-cobalt" />
          <h3 className="font-display text-[29px] font-semibold leading-[1.08] tracking-[-0.02em] text-ink">
            {item.label}
          </h3>
          <p
            className={cn(
              'pretty mt-[8px] max-w-[640px] leading-[1.38] text-ink-soft',
              i === 1 ? 'text-[31px] text-ink' : 'text-[24px]',
            )}
          >
            {item.body}
          </p>
        </Reveal>
      ))}
    </div>
  );
}

/* ============================================================
   01. TITLE
   ============================================================ */

function TitleSlide() {
  const slide = content.slides[0];
  const meta = slide.meta!;

  return (
    <div className="relative h-full w-full overflow-hidden bg-canvas text-ink">
      <Atmosphere />
      <div className="pointer-events-none absolute inset-[24px] border border-ink/[0.08]" />

      <div className="relative z-10 flex h-full flex-col justify-between px-[96px] pb-[58px] pt-[54px]">
        <div className="flex items-center justify-between font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <span>{meta.topLeft}</span>
          <span className="tnum text-ink/45">01 / {TOTAL}</span>
        </div>

        <div className="relative max-w-[1280px]">
          <Reveal delay={0.04}>
            <p className="font-accent text-[78px] italic leading-none text-cobalt">
              {slide.script}
            </p>
          </Reveal>
          <Reveal delay={0.13}>
            <h1 className="mt-[4px] font-display text-[207px] font-extrabold leading-[0.78] tracking-[-0.075em] text-ink">
              {slide.title}
            </h1>
          </Reveal>
          <Reveal delay={0.24}>
            <p className="mt-[26px] max-w-[920px] text-[30px] leading-[1.3] text-ink-soft">
              {slide.subtitle}
            </p>
          </Reveal>
          <Reveal delay={0.34}>
            <div className="mt-[32px] flex items-center gap-[14px]">
              <span className="h-px w-[92px] bg-cobalt" />
              <span className="h-[6px] w-[6px] bg-cobalt" />
            </div>
          </Reveal>
        </div>

        <div className="flex items-center justify-between font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <div className="flex items-center gap-[12px]">
            <span className="h-[7px] w-[7px] bg-cobalt" />
            <span className="h-px w-[52px] bg-ink/20" />
          </div>
          <span>{meta.location}</span>
        </div>
      </div>

      <KernelRing className="right-[64px] top-1/2 h-[620px] w-[620px] -translate-y-1/2 opacity-80" />
    </div>
  );
}

/* ============================================================
   02. CONTENTS
   ============================================================ */

function ContentsSlide() {
  const slide = content.slides[1];

  return (
    <SlideShell index={1} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-2 content-center gap-x-[82px] gap-y-[38px]">
        {slide.sections!.map((section, i) => (
          <Reveal key={section.label} delay={0.1 + i * 0.07}>
            <div className="border-t border-ink/15 pt-[18px]">
              <div className="flex items-start justify-between gap-[24px]">
                <h3 className="font-display text-[42px] font-semibold leading-[1.02] tracking-[-0.035em] text-ink">
                  {section.label}
                </h3>
                <span className="mt-[8px] h-[8px] w-[8px] shrink-0 bg-cobalt" />
              </div>
              <p className="mt-[12px] max-w-[700px] text-[24px] leading-[1.35] text-ink-soft">
                {section.body}
              </p>
            </div>
          </Reveal>
        ))}
      </div>
    </SlideShell>
  );
}

/* ============================================================
   03. TEAM
   ============================================================ */

function TeamSlide() {
  const slide = content.slides[2];

  return (
    <SlideShell index={2} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="flex h-full flex-col justify-between">
        <div>
          {slide.names!.map((name, i) => (
            <Reveal key={name} delay={0.1 + i * 0.06}>
              <div className="flex items-center gap-[18px] border-b border-ink/10 py-[14px]">
                <span className="h-[8px] w-[8px] shrink-0 bg-cobalt" />
                <span className="font-display text-[44px] font-semibold leading-[1.05] tracking-[-0.03em] text-ink">
                  {name}
                </span>
              </div>
            </Reveal>
          ))}
        </div>

        <Reveal delay={0.46}>
          <div className="mt-[18px] flex items-center gap-[16px] border-t border-ink/15 pt-[18px]">
            <span className="h-[8px] w-[8px] bg-coral" />
            <p className="text-[23px] leading-[1.35] text-ink-soft">{slide.teacher}</p>
          </div>
        </Reveal>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   04. BOOT
   ============================================================ */

function BootSlide() {
  const slide = content.slides[3];

  return (
    <SlideShell index={3} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[620px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[990px] justify-center justify-self-end"
          maxHeight={520}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   05. ARCHITECTURE
   ============================================================ */

function ArchitectureSlide() {
  const slide = content.slides[4];

  return (
    <SlideShell index={4} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[640px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[660px] justify-center justify-self-center"
          maxHeight={548}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   06. PROCESSES AND THREADS
   ============================================================ */

function ProcessesSlide() {
  const slide = content.slides[5];

  return (
    <SlideShell index={5} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[1000px] justify-center justify-self-end"
          maxHeight={420}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   07. CPU SCHEDULING
   ============================================================ */

function SchedulingSlide() {
  const slide = content.slides[6];

  return (
    <SlideShell index={6} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="flex h-full flex-col justify-center gap-[38px]">
        <Reveal delay={0.1}>
          <PolicyTable table={slide.table!} />
        </Reveal>
        <Reveal delay={0.34}>
          <p className="max-w-[1320px] border-l-2 border-cobalt pl-[18px] text-[22px] leading-[1.45] text-ink-soft">
            {slide.footnote}
          </p>
        </Reveal>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   08. SYNCHRONIZATION
   ============================================================ */

function SyncSlide() {
  const slide = content.slides[7];

  return (
    <SlideShell index={7} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-2 gap-[82px]">
        <div className="flex flex-col justify-center gap-[44px] border-r border-ink/10 pr-[70px]">
          {slide.items!.map((item, i) => (
            <Reveal key={item.label} delay={0.1 + i * 0.08}>
              <h3 className="font-display text-[40px] font-semibold leading-[1.05] tracking-[-0.03em] text-ink">
                {item.label}
              </h3>
              <p className="mt-[12px] max-w-[610px] text-[25px] leading-[1.4] text-ink-soft">
                {item.body}
              </p>
            </Reveal>
          ))}
        </div>

        <div className="flex flex-col justify-between">
          {slide.stats!.map((stat, i) => (
            <Reveal key={stat.value} delay={0.16 + i * 0.1}>
              <StatBlock stat={stat} index={i} />
            </Reveal>
          ))}
        </div>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   09. DEADLOCKS
   ============================================================ */

function DeadlockSlide() {
  const slide = content.slides[8];

  return (
    <SlideShell index={8} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[1050px] justify-center justify-self-end"
          maxHeight={330}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   10. MAIN MEMORY
   ============================================================ */

function MemorySlide() {
  const slide = content.slides[9];

  return (
    <SlideShell index={9} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <div className="relative flex items-center justify-center">
          <MemoryGrid />
          <Figure
            figure={slide.figure!}
            className="relative z-10 w-full max-w-[980px]"
            maxHeight={300}
          />
        </div>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   11. PAGING AND RING 3
   ============================================================ */

function PagingSlide() {
  const slide = content.slides[10];

  return (
    <SlideShell index={10} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <div className="relative flex items-center justify-center">
          <div aria-hidden className="absolute left-1/2 top-1/2 h-[430px] w-[430px] -translate-x-1/2 -translate-y-1/2 rounded-full border border-cobalt/15" />
          <div aria-hidden className="absolute left-1/2 top-1/2 h-[300px] w-[300px] -translate-x-1/2 -translate-y-1/2 rounded-full border border-dashed border-ink/15" />
          <Figure
            figure={slide.figure!}
            className="relative z-10 w-full max-w-[860px]"
            maxHeight={520}
          />
        </div>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   12. PAGE REPLACEMENT
   ============================================================ */

function ReplacementSlide() {
  const slide = content.slides[11];

  return (
    <SlideShell index={11} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[1040px] justify-center justify-self-end"
          maxHeight={455}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   13. RAMFS AND I/O
   ============================================================ */

function RamfsSlide() {
  const slide = content.slides[12];

  return (
    <SlideShell index={12} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[600px_1fr] gap-[70px]">
        <BulletList items={slide.items!} className="pt-[4px]" />
        <Figure
          figure={slide.figure!}
          className="max-w-[1000px] justify-center justify-self-end"
          maxHeight={380}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   14. TELEMETRY
   ============================================================ */

function TelemetrySlide() {
  const slide = content.slides[13];

  return (
    <SlideShell index={13} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="flex h-full flex-col justify-center gap-[46px]">
        <div className="grid grid-cols-[1fr_28px_1fr_28px_1fr_28px_1fr] items-stretch">
          {slide.flow!.map((item, i) => (
            <Fragment key={item.label}>
              <Reveal delay={0.08 + i * 0.08} className="h-full">
                <div className="flex h-full min-h-[232px] flex-col justify-between border-t-2 border-cobalt/65 bg-white/55 px-[24px] py-[22px]">
                  <div>
                    <span className="block h-[7px] w-[7px] bg-cobalt" />
                    <h3 className="mt-[20px] font-display text-[33px] font-semibold leading-[1.05] tracking-[-0.03em] text-ink">
                      {item.label}
                    </h3>
                  </div>
                  <p className="mt-[18px] text-[21px] leading-[1.36] text-ink-soft">
                    {item.body}
                  </p>
                </div>
              </Reveal>
              {i < slide.flow!.length - 1 ? (
                <div className="relative flex items-center justify-center text-cobalt/65">
                  <IconArrowRight size={19} />
                  <span className="pulse-dot absolute left-1/2 top-1/2 h-[4px] w-[4px] -translate-x-1/2 -translate-y-1/2 rounded-full bg-cobalt" />
                </div>
              ) : null}
            </Fragment>
          ))}
        </div>

        <Reveal delay={0.42}>
          <p className="max-w-[1420px] border-l-2 border-cobalt pl-[18px] text-[22px] leading-[1.45] text-ink-soft">
            {slide.footnote}
          </p>
        </Reveal>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   15. INSTALLATION AND USE
   ============================================================ */

function InstallSlide() {
  const slide = content.slides[14];

  return (
    <SlideShell index={14} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-2 content-center gap-x-[82px] gap-y-[40px]">
        {slide.items!.map((item, i) => (
          <Reveal key={item.label} delay={0.1 + i * 0.07}>
            <div className="border-t border-ink/15 pt-[16px]">
              <h3 className="font-mono text-[12px] uppercase tracking-[0.16em] text-cobalt">
                {item.label}
              </h3>
              {i === 0 ? (
                <code className="mt-[14px] block border border-ink/12 bg-white px-[18px] py-[16px] font-mono text-[20px] leading-[1.55] text-ink">
                  {item.body}
                </code>
              ) : (
                <p className="mt-[13px] max-w-[700px] text-[23px] leading-[1.42] text-ink-soft">
                  {item.body}
                </p>
              )}
            </div>
          </Reveal>
        ))}
      </div>
    </SlideShell>
  );
}

/* ============================================================
   16. LIVE DEMO
   ============================================================ */

function DemoSlide() {
  const slide = content.slides[15];

  return (
    <SlideShell index={15} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[660px_1fr] gap-[70px]">
        <div className="flex flex-col justify-center gap-[36px]">
          {slide.commands!.map((item, i) => (
            <Reveal key={item.label} delay={0.1 + i * 0.08}>
              <div className="border-t border-ink/15 pt-[15px]">
                <div className="flex items-center gap-[10px]">
                  <span className="h-[7px] w-[7px] bg-cobalt" />
                  <h3 className="font-mono text-[11px] uppercase tracking-[0.18em] text-cobalt">
                    {item.label}
                  </h3>
                </div>
                <p className="mt-[10px] font-mono text-[27px] leading-[1.4] text-ink">
                  {item.body}
                </p>
              </div>
            </Reveal>
          ))}
        </div>

        <Figure
          figure={slide.figure!}
          className="max-w-[760px] justify-center justify-self-end"
          maxHeight={540}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   17. VALIDATION MATRIX
   ============================================================ */

function ValidationSlide() {
  const slide = content.slides[16];

  return (
    <SlideShell index={16} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="flex h-full flex-col justify-center gap-[40px]">
        <Reveal delay={0.1}>
          <ValidationTable table={slide.table!} />
        </Reveal>
        <Reveal delay={0.34}>
          <p className="max-w-[1360px] border-l-2 border-cobalt pl-[18px] text-[22px] leading-[1.45] text-ink-soft">
            {slide.footnote}
          </p>
        </Reveal>
      </div>
    </SlideShell>
  );
}

/* ============================================================
   18. CPU EXPERIMENT
   ============================================================ */

function CpuExperimentSlide() {
  const slide = content.slides[17];

  return (
    <SlideShell index={17} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="grid h-full grid-cols-[660px_1fr] gap-[70px]">
        <ExperimentList items={slide.items!} />
        <Figure
          figure={slide.figure!}
          className="max-w-[1040px] justify-center justify-self-end"
          maxHeight={455}
        />
      </div>
    </SlideShell>
  );
}

/* ============================================================
   19. CONCLUSIONS
   ============================================================ */

function ConclusionsSlide() {
  const slide = content.slides[18];

  return (
    <SlideShell index={18} total={TOTAL} title={slide.title} subtitle={slide.subtitle}>
      <div className="flex h-full flex-col justify-center">
        {slide.items!.map((item, i) => (
          <Reveal key={item.label} delay={0.1 + i * 0.08}>
            <div className="grid grid-cols-[360px_1fr] gap-[60px] border-t border-ink/15 py-[29px] last:border-b">
              <div className="flex items-start gap-[14px]">
                <span className="mt-[9px] h-[8px] w-[8px] shrink-0 bg-cobalt" />
                <h3 className="font-display text-[34px] font-semibold leading-[1.05] tracking-[-0.03em] text-ink">
                  {item.label}
                </h3>
              </div>
              <p className="max-w-[960px] text-[24px] leading-[1.42] text-ink-soft">
                {item.body}
              </p>
            </div>
          </Reveal>
        ))}
      </div>
    </SlideShell>
  );
}

/* ============================================================
   20. CLOSING
   ============================================================ */

function ClosingSlide() {
  const slide = content.slides[19];
  const meta = slide.meta!;

  return (
    <div className="relative h-full w-full overflow-hidden bg-canvas text-ink">
      <Atmosphere />
      <div className="pointer-events-none absolute inset-[24px] border border-ink/[0.08]" />

      <div className="relative z-10 flex h-full flex-col justify-between px-[96px] pb-[58px] pt-[54px]">
        <div className="flex items-center justify-between font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <span>{meta.topLeft}</span>
          <span className="tnum text-ink/45">20 / {TOTAL}</span>
        </div>

        <div className="relative max-w-[1280px]">
          <Reveal delay={0.04}>
            <p className="font-accent text-[78px] italic leading-none text-cobalt">
              {slide.script}
            </p>
          </Reveal>
          <Reveal delay={0.13}>
            <h1 className="mt-[4px] font-display text-[207px] font-extrabold leading-[0.78] tracking-[-0.075em] text-ink">
              {slide.title}
            </h1>
          </Reveal>
          <Reveal delay={0.24}>
            <p className="mt-[26px] max-w-[980px] text-[30px] leading-[1.3] text-ink-soft">
              {slide.subtitle}
            </p>
          </Reveal>
          <Reveal delay={0.34}>
            <div className="mt-[32px] flex items-center gap-[14px]">
              <span className="h-px w-[92px] bg-cobalt" />
              <span className="h-[6px] w-[6px] bg-cobalt" />
            </div>
          </Reveal>
        </div>

        <div className="flex items-center justify-between font-mono text-[11px] uppercase tracking-[0.18em] text-muted">
          <div className="flex items-center gap-[12px]">
            <span className="h-[7px] w-[7px] bg-cobalt" />
            <span className="h-px w-[52px] bg-ink/20" />
          </div>
          <span>{meta.location}</span>
        </div>
      </div>

      <KernelRing className="right-[64px] top-1/2 h-[620px] w-[620px] -translate-y-1/2 opacity-80" />
    </div>
  );
}

/* ============================================================
   REGISTRY
   ============================================================ */

const slideComponents: ComponentType[] = [
  TitleSlide,
  ContentsSlide,
  TeamSlide,
  BootSlide,
  ArchitectureSlide,
  ProcessesSlide,
  SchedulingSlide,
  SyncSlide,
  DeadlockSlide,
  MemorySlide,
  PagingSlide,
  ReplacementSlide,
  RamfsSlide,
  TelemetrySlide,
  InstallSlide,
  DemoSlide,
  ValidationSlide,
  CpuExperimentSlide,
  ConclusionsSlide,
  ClosingSlide,
];

export const slides = content.slides.map((slide, index) => ({
  title: slide.title,
  notes: slide.notes ?? '',
  component: slideComponents[index],
}));
