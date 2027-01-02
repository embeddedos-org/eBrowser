import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render } from '@testing-library/react';
import '@/i18n/config';
import App from './App';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/components/BrowserShell', () => ({ default: () => <textarea /> }));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().updateSettings({ theme: 'light' }); // jsdom has no matchMedia for the system theme
  store().setActiveTab(store().tabs[0].id);
});

describe('Spell Check setting', () => {
  it('is applied to the whole document', () => {
    render(<App />);
    expect(document.documentElement).toHaveAttribute('spellcheck', 'true');
    act(() => store().updateSettings({ enableSpellCheck: false }));
    expect(document.documentElement).toHaveAttribute('spellcheck', 'false');
  });
});
