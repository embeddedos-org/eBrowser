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

describe('Ctrl+1 to Ctrl+9', () => {
  it('count the tabs in the order of the tab bar, with pinned tabs first', () => {
    store().openTab('https://a.test/');
    store().openTab('https://pinned.test/');
    store().pinTab(store().activeTabId!);
    renderHook(() => useKeyboardShortcuts());
    press({ key: '3', ctrlKey: true });
    expect(url()).toBe('https://a.test/');
    press({ key: '1', ctrlKey: true });
    expect(url()).toBe('https://pinned.test/');
    press({ key: '2', ctrlKey: true });
    expect(url()).toBe('about:newtab');
  });
});
