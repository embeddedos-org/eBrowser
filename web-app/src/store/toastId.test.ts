import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { useBrowserStore } from './browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

afterEach(() => { vi.useRealTimers(); });

describe('two messages in the same millisecond', () => {
  it('are closed one at a time', () => {
    vi.useFakeTimers();
    store().addToast({ type: 'info', message: 'first' });
    store().addToast({ type: 'info', message: 'second' });
    store().removeToast(store().toasts[0].id);
    expect(store().toasts.map(t => t.message)).toEqual(['second']);
  });
});
