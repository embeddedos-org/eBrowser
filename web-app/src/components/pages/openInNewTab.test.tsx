import { beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import HistoryPage from './HistoryPage';
import { useBrowserStore } from '@/store/browserStore';
import BookmarksPage from './BookmarksPage';
import { bookmarkDB, historyDB } from '@/utils/database';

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

describe('"Open in new tab"', () => {
  it('opens a page of the history in a tab of eBrowser', async () => {
    const open = vi.spyOn(window, 'open').mockReturnValue(null);
    vi.mocked(historyDB.getRecent).mockResolvedValue([{ id: 1, url: 'https://a.test/', title: 'A', visitedAt: new Date(), visitCount: 1 }]);
    render(<HistoryPage />);
    fireEvent.click(await screen.findByTitle('Open in new tab'));
    expect(open).not.toHaveBeenCalled();
    expect(store().tabs.map(t => t.url)).toEqual(['about:newtab', 'https://a.test/']);
  });

  it('opens a bookmark in a tab of eBrowser', async () => {
    const open = vi.spyOn(window, 'open').mockReturnValue(null);
    vi.mocked(bookmarkDB.getAll).mockResolvedValue([{ id: 1, url: 'https://b.test/', title: 'B', createdAt: new Date() }]);
    render(<BookmarksPage />);
    fireEvent.click(await screen.findByTitle('Open in new tab'));
    expect(open).not.toHaveBeenCalled();
    expect(store().tabs.map(t => t.url)).toEqual(['about:newtab', 'https://b.test/']);
  });
});
