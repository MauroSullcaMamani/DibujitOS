import architecture from './assets/architecture.png';
import boot from './assets/boot.png';
import cpu from './assets/cpu.png';
import deadlock from './assets/deadlock.png';
import help from './assets/help.png';
import memory from './assets/memory.png';
import paging from './assets/paging.png';
import processes from './assets/processes.png';
import ramfs from './assets/ramfs.png';
import replacement from './assets/replacement.png';

export const figures = {
  architecture,
  boot,
  cpu,
  deadlock,
  help,
  memory,
  paging,
  processes,
  ramfs,
  replacement,
} as const;

export type FigureKey = keyof typeof figures;
