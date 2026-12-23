import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { renderHook } from '@testing-library/react';
import { useNetworkStatus } from './useNetworkStatus';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

afterEach(() => { vi.restoreAllMocks(); });

describe('starting without a connection', () => {
  it('reports offline', () => {
    vi.spyOn(navigator, 'onLine', 'get').mockReturnValue(false);
    renderHook(() => useNetworkStatus());
    expect(store().networkStatus).toBe('offline');
  });

  it('reports online when there is a connection', () => {
    vi.spyOn(navigator, 'onLine', 'get').mockReturnValue(true);
    renderHook(() => useNetworkStatus());
    expect(store().networkStatus).toBe('online');
  });
});
