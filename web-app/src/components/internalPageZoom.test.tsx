import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render, screen } from '@testing-library/react';
import '@/i18n/config';
import WebView from './WebView';
import { useBrowserStore } from '@/store/browserStore';

vi.mock('@/utils/database', () => ({
  bookmarkDB: {
    isBookmarked: vi.fn(async () => false),
    search: vi.fn(async () => []),
    getAll: vi.fn(async () => []),
    getByUrl: vi.fn(async () => undefined),
    add: vi.fn(async () => 1),
    update: vi.fn(async () => 1),
    delete: vi.fn(async () => undefined),
  },
  historyDB: {
    getRecent: vi.fn(async () => []),
    search: vi.fn(async () => []),
    add: vi.fn(async () => undefined),
    clear: vi.fn(async () => undefined),
    deleteEntry: vi.fn(async () => undefined),
  },
  downloadDB: { getAll: vi.fn(async () => []) },
  readingListDB: { getAll: vi.fn(async () => []), add: vi.fn(async () => 1) },
  passwordDB: { getAll: vi.fn(async () => []) },
  onDataChange: () => () => {},
}));

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

function Page() {
  return <WebView tab={useBrowserStore().getActiveTab()!} />;
}

describe('zoom of an internal page', () => {
  it('follows the zoom of the tab', () => {
    store().navigateTo('ebrowser://about');
    render(<Page />);
    const zoom = () => {
      for (let el = screen.getByText('How We Compare').parentElement; el; el = el.parentElement) {
        const value = (el.style as { zoom?: string | number }).zoom;
        if (value) return Number(value);
      }
      return undefined;
    };
    act(() => store().updateTab(store().activeTabId!, { zoom: 150 }));
    expect(zoom()).toBe(1.5);
    act(() => store().updateTab(store().activeTabId!, { zoom: 100 }));
    expect(zoom()).toBe(1);
  });
});
