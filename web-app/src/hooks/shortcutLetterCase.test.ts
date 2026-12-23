import { beforeEach, describe, expect, it } from 'vitest';
import { fireEvent, renderHook } from '@testing-library/react';
import { useKeyboardShortcuts } from './useKeyboardShortcuts';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const press = (init: KeyboardEventInit) => fireEvent.keyDown(window, init);
const url = () => store().getActiveTab()?.url;

describe('letter shortcuts', () => {
  it('work while Caps Lock is on', () => {
    renderHook(() => useKeyboardShortcuts());
    press({ key: 'T', ctrlKey: true });
    expect(store().tabs).toHaveLength(2);
    press({ key: 'W', ctrlKey: true });
    expect(store().tabs).toHaveLength(1);
  });

  it('use Shift, not the case of the letter, to tell shortcuts apart', () => {
    store().openTab('https://closed.test/');
    store().closeTab(store().activeTabId!);
    renderHook(() => useKeyboardShortcuts());
    // Command+Shift+T on macOS, and Ctrl+Shift+T with Caps Lock, report "t"
    press({ key: 't', metaKey: true, shiftKey: true });
    expect(url()).toBe('https://closed.test/');
    press({ key: 'n', metaKey: true, shiftKey: true });
    expect(store().getActiveTab()?.isIncognito).toBe(true);
  });

  it('do not run when Shift is added to a shortcut without Shift', () => {
    renderHook(() => useKeyboardShortcuts());
    press({ key: 'W', ctrlKey: true, shiftKey: true });
    press({ key: 'K', ctrlKey: true, shiftKey: true });
    expect(store().recentlyClosed).toHaveLength(0);
    expect(store().showCommandPalette).toBe(false);
  });
});
