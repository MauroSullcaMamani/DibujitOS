import type { FigureKey } from '../assets';

export type Meta = {
  topLeft: string;
  location: string;
  project?: string;
};

export type Item = {
  label: string;
  body: string;
};

export type Stat = {
  value: string;
  label: string;
};

export type FigureData = {
  key: FigureKey;
  alt: string;
  caption: string;
  variant?: 'paper' | 'terminal';
};

export type TableData = {
  headers: string[];
  rows: string[][];
};

export type SlideContent = {
  id: number;
  title: string;
  subtitle?: string;
  script?: string;
  meta?: Meta;
  sections?: Item[];
  items?: Item[];
  names?: string[];
  teacher?: string;
  table?: TableData;
  stats?: Stat[];
  flow?: Item[];
  commands?: Item[];
  figure?: FigureData;
  footnote?: string;
  notes?: string;
};

export type DeckContent = {
  meta: Meta & { project: string };
  slides: SlideContent[];
};
