import { useCallback, useEffect, useRef, useState } from 'react';
import { AnimatePresence, motion, useReducedMotion } from 'motion/react';
import { figures } from '../assets';
import { slides } from '../slides';
import { Controls } from './Controls';
import { NotesPanel } from './NotesPanel';
import { Overview } from './Overview';

export default function Deck() {
  const [index, setIndex] = useState(0);
  const [direction, setDirection] = useState(1);
  const [overviewOpen, setOverviewOpen] = useState(false);
  const [notesOpen, setNotesOpen] = useState(false);
  const [isFullscreen, setIsFullscreen] = useState(false);
  const [viewport, setViewport] = useState({ width: 1920, height: 1080 });
  const reducedMotion = useReducedMotion();
  const touchStart = useRef<{ x: number; y: number } | null>(null);
  const indexRef = useRef(index);

  const goTo = useCallback(
    (next: number, dir?: number) => {
      const clamped = Math.max(0, Math.min(slides.length - 1, next));
      if (clamped === index) return;
      setDirection(dir ?? (clamped > index ? 1 : -1));
      setIndex(clamped);
    },
    [index],
  );

  const next = useCallback(() => goTo(index + 1, 1), [goTo, index]);
  const prev = useCallback(() => goTo(index - 1, -1), [goTo, index]);

  const toggleFullscreen = useCallback(async () => {
    try {
      if (!document.fullscreenElement) {
        await document.documentElement.requestFullscreen();
      } else {
        await document.exitFullscreen();
      }
    } catch {
      // Fullscreen can be blocked by browser policy; keep the deck usable.
    }
  }, []);

  useEffect(() => {
    const updateViewport = () => {
      setViewport({ width: window.innerWidth, height: window.innerHeight });
    };
    updateViewport();
    window.addEventListener('resize', updateViewport);
    return () => window.removeEventListener('resize', updateViewport);
  }, []);

  useEffect(() => {
    const preload = () => {
      Object.values(figures).forEach((src) => {
        const image = new Image();
        image.src = src;
      });
    };
    preload();
  }, []);

  useEffect(() => {
    const onKeyDown = (event: KeyboardEvent) => {
      if (event.metaKey || event.ctrlKey || event.altKey) return;

      const target = event.target instanceof HTMLElement ? event.target : null;
      if (target?.closest('input, textarea, [contenteditable="true"]')) return;
      if (event.key === ' ' && target?.closest('button')) return;

      if (
        event.key === ' ' ||
        event.key === 'Spacebar' ||
        event.key === 'ArrowRight' ||
        event.key === 'ArrowDown' ||
        event.key === 'PageDown'
      ) {
        event.preventDefault();
        next();
        return;
      }

      if (event.key === 'ArrowLeft' || event.key === 'ArrowUp' || event.key === 'PageUp') {
        event.preventDefault();
        prev();
        return;
      }

      if (event.key === 'Home') {
        event.preventDefault();
        goTo(0, -1);
        return;
      }

      if (event.key === 'End') {
        event.preventDefault();
        goTo(slides.length - 1, 1);
        return;
      }

      if (event.key === 'o' || event.key === 'O') {
        event.preventDefault();
        setOverviewOpen((open) => !open);
        setNotesOpen(false);
        return;
      }

      if (event.key === 'n' || event.key === 'N') {
        event.preventDefault();
        setNotesOpen((open) => !open);
        setOverviewOpen(false);
        return;
      }

      if (event.key === 'f' || event.key === 'F') {
        event.preventDefault();
        void toggleFullscreen();
        return;
      }

      if (event.key === 'Escape') {
        setOverviewOpen(false);
        setNotesOpen(false);
      }
    };

    window.addEventListener('keydown', onKeyDown);
    return () => window.removeEventListener('keydown', onKeyDown);
  }, [goTo, next, prev, toggleFullscreen]);

  useEffect(() => {
    let accumulated = 0;
    let locked = false;
    let unlockTimer: number | undefined;

    const onWheel = (event: WheelEvent) => {
      if (overviewOpen || notesOpen) return;
      const target = event.target instanceof HTMLElement ? event.target : null;
      if (target?.closest('.notes-panel, .overview')) return;

      event.preventDefault();
      if (locked) return;

      accumulated += event.deltaY + event.deltaX;
      if (Math.abs(accumulated) < 48) return;

      const dir = accumulated > 0 ? 1 : -1;
      accumulated = 0;
      locked = true;
      unlockTimer = window.setTimeout(() => {
        locked = false;
      }, 650);

      goTo(index + dir, dir);
    };

    window.addEventListener('wheel', onWheel, { passive: false });
    return () => {
      window.removeEventListener('wheel', onWheel);
      if (unlockTimer) window.clearTimeout(unlockTimer);
    };
  }, [goTo, index, notesOpen, overviewOpen]);

  useEffect(() => {
    const onTouchStart = (event: TouchEvent) => {
      if (event.touches.length !== 1) {
        touchStart.current = null;
        return;
      }
      touchStart.current = {
        x: event.touches[0].clientX,
        y: event.touches[0].clientY,
      };
    };

    const onTouchEnd = (event: TouchEvent) => {
      if (!touchStart.current || !event.changedTouches.length) return;
      const dx = event.changedTouches[0].clientX - touchStart.current.x;
      const dy = event.changedTouches[0].clientY - touchStart.current.y;
      touchStart.current = null;

      if (overviewOpen || notesOpen) return;
      if (Math.abs(dx) > 52 && Math.abs(dx) > Math.abs(dy)) {
        if (dx < 0) next();
        else prev();
      }
    };

    window.addEventListener('touchstart', onTouchStart, { passive: true });
    window.addEventListener('touchend', onTouchEnd, { passive: true });
    return () => {
      window.removeEventListener('touchstart', onTouchStart);
      window.removeEventListener('touchend', onTouchEnd);
    };
  }, [next, notesOpen, overviewOpen, prev]);

  useEffect(() => {
    const onChange = () => setIsFullscreen(Boolean(document.fullscreenElement));
    document.addEventListener('fullscreenchange', onChange);
    return () => document.removeEventListener('fullscreenchange', onChange);
  }, []);

  useEffect(() => {
    indexRef.current = index;
  }, [index]);

  useEffect(() => {
    const applyHash = () => {
      const match = window.location.hash.match(/^#(\d+)$/);
      if (!match) return;
      const target = Number(match[1]);
      if (target >= 1 && target <= slides.length) {
        const nextIndex = target - 1;
        if (nextIndex !== indexRef.current) {
          setDirection(nextIndex > indexRef.current ? 1 : -1);
          setIndex(nextIndex);
        }
      }
    };

    applyHash();
    window.addEventListener('hashchange', applyHash);
    return () => window.removeEventListener('hashchange', applyHash);
  }, []);

  useEffect(() => {
    const hash = `#${index + 1}`;
    if (window.location.hash !== hash) {
      try {
        window.history.replaceState(null, '', hash);
      } catch {
        try {
          window.location.hash = hash;
        } catch {
          // Opening the single file directly can restrict history updates.
        }
      }
    }
    document.title = `${slides[index].title} · DibujitOS`;
  }, [index]);

  const scale = Math.min(viewport.width / 1920, viewport.height / 1080);
  const offsetX = (viewport.width - 1920 * scale) / 2;
  const offsetY = (viewport.height - 1080 * scale) / 2;

  const ease = [0.16, 1, 0.3, 1] as const;
  const slideVariants = {
    enter: (dir: number) => ({
      opacity: 0,
      x: reducedMotion ? 0 : dir > 0 ? 64 : -64,
      scale: reducedMotion ? 1 : 0.992,
    }),
    center: { opacity: 1, x: 0, scale: 1 },
    exit: (dir: number) => ({
      opacity: 0,
      x: reducedMotion ? 0 : dir > 0 ? -64 : 64,
      scale: reducedMotion ? 1 : 0.992,
    }),
  };

  const Slide = slides[index].component;
  const notes = slides[index].notes ?? '';

  return (
    <div className="deck-viewport" aria-label="Presentación DibujitOS">
      <main
        className="deck-stage"
        style={{
          transform: `translate(${offsetX}px, ${offsetY}px) scale(${scale})`,
        }}
      >
        <AnimatePresence initial={false} custom={direction}>
          <motion.section
            key={index}
            custom={direction}
            variants={slideVariants}
            initial="enter"
            animate="center"
            exit="exit"
            transition={{ duration: 0.55, ease }}
            className="slide"
          >
            <Slide />
          </motion.section>
        </AnimatePresence>
      </main>

      <p className="sr-only" aria-live="polite">
        Diapositiva {index + 1} de {slides.length}: {slides[index].title}
      </p>

      <Controls
        index={index}
        total={slides.length}
        notesOpen={notesOpen}
        isFullscreen={isFullscreen}
        onPrev={prev}
        onNext={next}
        onOverview={() => {
          setOverviewOpen((open) => !open);
          setNotesOpen(false);
        }}
        onNotes={() => {
          setNotesOpen((open) => !open);
          setOverviewOpen(false);
        }}
        onFullscreen={() => void toggleFullscreen()}
      />

      <AnimatePresence>
        {overviewOpen ? (
          <Overview
            slides={slides}
            current={index}
            onSelect={(target) => {
              goTo(target, target > index ? 1 : -1);
              setOverviewOpen(false);
            }}
            onClose={() => setOverviewOpen(false)}
          />
        ) : null}
      </AnimatePresence>

      <AnimatePresence>
        {notesOpen ? (
          <NotesPanel
            title={slides[index].title}
            notes={notes}
            index={index}
            total={slides.length}
            onClose={() => setNotesOpen(false)}
          />
        ) : null}
      </AnimatePresence>
    </div>
  );
}
