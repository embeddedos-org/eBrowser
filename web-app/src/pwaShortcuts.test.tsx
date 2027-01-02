import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render } from '@testing-library/react';
import { StrictMode } from 'react';
import '@/i18n/config';
import App from './App';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/components/BrowserShell', () => ({ default: () => null }));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().updateSettings({ theme: 'light' }); // jsdom has no matchMedia for the system theme
  store().setActiveTab(store().tabs[0].id);
});

const start = (path: string) => {
  window.history.replaceState(null, '', path);
  render(<StrictMode><App /></StrictMode>);
};

describe('shortcuts of the installed app', () => {
  it('open the history and the bookmarks', () => {
    start('/?page=history');
    expect(store().getActiveTab()).toMatchObject({ url: 'ebrowser://history', history: ['about:newtab', 'ebrowser://history'] });
    // A reload does not open the page again
    expect(window.location.search).toBe('');
    start('/?page=bookmarks');
    expect(store().getActiveTab()?.url).toBe('ebrowser://bookmarks');
  });

  it('do not open anything else', () => {
    start('/?page=passwords');
    expect(store().getActiveTab()?.url).toBe('about:newtab');
  });
});
