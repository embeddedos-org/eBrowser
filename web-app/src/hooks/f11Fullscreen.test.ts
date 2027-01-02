import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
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

let element: Element | null = null;
const root = document.documentElement;
const change = (to: Element | null) => { element = to; fireEvent(document, new Event('fullscreenchange')); };

beforeEach(() => {
  element = null;
  Object.defineProperty(document, 'fullscreenElement', { configurable: true, get: () => element });
  root.requestFullscreen = vi.fn(async () => change(root));
  document.exitFullscreen = vi.fn(async () => change(null));
});

afterEach(() => { Reflect.deleteProperty(document, 'fullscreenElement'); });

describe('F11', () => {
  it('enters and leaves full screen', () => {
    renderHook(() => useKeyboardShortcuts());
    press({ key: 'F11' });
    expect(root.requestFullscreen).toHaveBeenCalledTimes(1);
    expect(store().isFullscreen).toBe(true);
    press({ key: 'F11' });
    expect(document.exitFullscreen).toHaveBeenCalledTimes(1);
    expect(store().isFullscreen).toBe(false);
  });

  it('shows the toolbars again when full screen ends with Escape', () => {
    renderHook(() => useKeyboardShortcuts());
    press({ key: 'F11' });
    change(null);
    expect(store().isFullscreen).toBe(false);
  });

  it('does not hide the toolbars when a video on a page is full screen', () => {
    renderHook(() => useKeyboardShortcuts());
    change(document.body);
    expect(store().isFullscreen).toBe(false);
  });
});
