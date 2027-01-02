import { beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import App from './App';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/components/BrowserShell', () => ({ default: () => <><input aria-label="field" /><textarea aria-label="note" /><p>text</p></> }));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().updateSettings({ theme: 'light' }); // jsdom has no matchMedia for the system theme
  store().setActiveTab(store().tabs[0].id);
});

describe('right click', () => {
  it('opens the menu of the browser in text fields, for copy and paste', () => {
    render(<App />);
    // fireEvent returns false when the default action was prevented
    expect(fireEvent.contextMenu(screen.getByLabelText('field'))).toBe(true);
    expect(fireEvent.contextMenu(screen.getByLabelText('note'))).toBe(true);
  });

  it('stays blocked elsewhere', () => {
    render(<App />);
    expect(fireEvent.contextMenu(screen.getByText('text'))).toBe(false);
  });
});
