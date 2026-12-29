import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render } from '@testing-library/react';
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

describe('internal pages', () => {
  it('finish loading and get their own title', () => {
    store().updateTab(store().activeTabId!, { title: 'Example', favicon: 'https://a.test/icon.png' });
    render(<Page />);
    act(() => store().navigateTo('ebrowser://reading-list'));
    expect(store().getActiveTab()).toMatchObject({ title: 'Reading List', isLoading: false, status: 'complete' });
    expect(store().getActiveTab()?.favicon).toBeUndefined();
  });

  it('finish loading after a reload, and so does a blank page', () => {
    render(<Page />);
    act(() => store().navigateTo('ebrowser://about'));
    act(() => store().reload());
    expect(store().getActiveTab()?.isLoading).toBe(false);
    act(() => store().navigateTo('about:blank'));
    expect(store().getActiveTab()).toMatchObject({ title: 'Blank', isLoading: false });
  });
});
