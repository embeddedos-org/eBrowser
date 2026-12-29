import { afterEach, beforeEach, describe, expect, it } from 'vitest';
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

afterEach(() => { document.documentElement.classList.remove('dark'); });

const toggle = () => {
  const { unmount } = render(<CommandPalette />);
  fireEvent.click(screen.getByText('Toggle Dark Mode'));
  unmount();
};

describe('Toggle Dark Mode with the system theme', () => {
  it('changes to light when the system is dark', () => {
    document.documentElement.classList.add('dark');
    toggle();
    expect(store().settings.theme).toBe('light');
  });

  it('changes to dark when the system is light', () => {
    toggle();
    expect(store().settings.theme).toBe('dark');
  });
});
