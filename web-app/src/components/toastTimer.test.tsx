import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render } from '@testing-library/react';
import ToastContainer from './ToastContainer';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

afterEach(() => { vi.useRealTimers(); });

describe('a message on screen', () => {
  it('disappears after its time, also when the store changes meanwhile', () => {
    vi.useFakeTimers();
    render(<ToastContainer />);
    act(() => store().addToast({ type: 'info', message: 'first', duration: 3000 }));
    for (let i = 0; i < 3; i++) {
      act(() => { vi.advanceTimersByTime(1000); });
      act(() => store().openTab());
    }
    expect(store().toasts).toHaveLength(0);
  });
});
