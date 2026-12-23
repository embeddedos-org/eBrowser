import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render } from '@testing-library/react';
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

function readingTab() {
  store().navigateTo('https://a.test/');
  store().navigateTo('https://b.test/');
  store().updateTab(store().activeTabId!, { readingMode: true });
  return render(<Page />).container;
}

describe('leaving a page that is in reading mode', () => {
  it('loads the new page', () => {
    const page = readingTab();
    expect(page.querySelector('iframe')).toBeNull();
    act(() => store().navigateTo('https://c.test/'));
    expect(page.querySelector('iframe')).toHaveAttribute('src', 'https://c.test/');
  });

  it('loads the page on back, forward and reload', () => {
    const page = readingTab();
    const actions = [
      [() => store().goBack(), 'https://a.test/'],
      [() => store().goForward(), 'https://b.test/'],
      [() => store().reload(), 'https://b.test/'],
    ] as const;
    for (const [go, url] of actions) {
      act(() => store().updateTab(store().activeTabId!, { readingMode: true }));
      act(go);
      expect(page.querySelector('iframe')).toHaveAttribute('src', url);
    }
  });
});
