import { beforeEach, describe, expect, it } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import CommandPalette from './CommandPalette';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const input = () => screen.getByPlaceholderText('Type a command or search...');
const url = () => store().getActiveTab()?.url;

describe('command palette', () => {
  beforeEach(() => {
    store().toggleCommandPalette();
    render(<CommandPalette />);
  });

  it('runs the first match with Enter', () => {
    fireEvent.change(input(), { target: { value: 'reading' } });
    fireEvent.keyDown(input(), { key: 'Enter' });
    expect(url()).toBe('ebrowser://reading-list');
    expect(store().showCommandPalette).toBe(false);
  });

  it('chooses another match with the arrow keys', () => {
    fireEvent.change(input(), { target: { value: 'pages' } });
    fireEvent.keyDown(input(), { key: 'ArrowDown' });
    fireEvent.keyDown(input(), { key: 'ArrowDown' });
    fireEvent.keyDown(input(), { key: 'ArrowUp' });
    fireEvent.keyDown(input(), { key: 'Enter' });
    expect(url()).toBe('ebrowser://bookmarks');
  });

  it('does nothing with Enter when nothing matches', () => {
    fireEvent.change(input(), { target: { value: 'zzz' } });
    fireEvent.keyDown(input(), { key: 'Enter' });
    expect(store().showCommandPalette).toBe(true);
  });
});
