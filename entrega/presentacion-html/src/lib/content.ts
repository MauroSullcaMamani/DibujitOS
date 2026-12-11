import raw from '../content.json';
import type { DeckContent } from './types';

export const content = raw as unknown as DeckContent;

export function slideAt(index: number) {
  return content.slides[index];
}
