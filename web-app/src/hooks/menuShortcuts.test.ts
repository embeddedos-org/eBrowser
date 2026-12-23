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

describe('shortcuts that the menu shows', () => {
  it('Ctrl+, opens the settings', () => {
    renderHook(() => useKeyboardShortcuts());
    expect(press({ key: ',', ctrlKey: true })).toBe(false);
    expect(url()).toBe('ebrowser://settings');
  });

  it('Alt+R turns reading mode on and off', () => {
    renderHook(() => useKeyboardShortcuts());
    // macOS reports another character while Option is held, so the code counts
    press({ key: '®', code: 'KeyR', altKey: true });
    expect(store().getActiveTab()?.readingMode).toBe(true);
    press({ key: 'r', code: 'KeyR', altKey: true });
    expect(store().getActiveTab()?.readingMode).toBe(false);
  });
});
