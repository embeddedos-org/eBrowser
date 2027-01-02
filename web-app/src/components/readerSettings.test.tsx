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

describe('reading mode', () => {
  it('uses the font and the background from the settings', () => {
    store().navigateTo('https://a.test/');
    store().updateTab(store().activeTabId!, { title: 'Article', readingMode: true });
    const { container } = render(<Page />);
    const article = () => screen.getByRole('heading', { name: 'Article' }).parentElement!;
    const page = () => container.firstElementChild as HTMLElement;

    act(() => store().updateSettings({ readerFontFamily: 'Inter, sans-serif', readerBackground: 'sepia' }));
    expect(article().style.fontFamily).toBe('Inter, sans-serif');
    expect(page().style.backgroundColor).toBe('rgb(244, 236, 216)');
    const sepiaText = article().style.color;
    act(() => store().updateSettings({ readerBackground: 'dark' }));
    expect(page().style.backgroundColor).toBe('rgb(32, 33, 36)');
    expect(article().style.color).not.toBe(sepiaText);
  });
});
