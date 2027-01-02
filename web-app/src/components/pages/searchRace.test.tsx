import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, fireEvent, render, screen } from '@testing-library/react';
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

const row = (title: string) => ({ id: title.length, url: `https://${title.toLowerCase()}.test/`, title, visitedAt: new Date(), createdAt: new Date(), visitCount: 1 });

async function searchTwice(search: unknown, placeholder: string) {
  let answerFirst: (rows: unknown[]) => void = () => {};
  vi.mocked(search as typeof historyDB.search).mockImplementation(((q: string) =>
    q === 'g' ? new Promise(r => { answerFirst = r; }) : Promise.resolve([row('Git')])) as never);
  const box = screen.getByPlaceholderText(placeholder);
  fireEvent.change(box, { target: { value: 'g' } });
  fireEvent.change(box, { target: { value: 'gi' } });
  await screen.findByText('Git');
  await act(async () => answerFirst([row('Google')]));
  expect(screen.queryByText('Google')).toBeNull();
  expect(screen.getByText('Git')).toBeInTheDocument();
}

describe('a search that takes longer than the next one', () => {
  it('does not replace the results in the history', async () => {
    render(<HistoryPage />);
    await searchTwice(historyDB.search, 'Search History');
  });

  it('does not replace the results in the bookmarks', async () => {
    render(<BookmarksPage />);
    await searchTwice(bookmarkDB.search, 'Search Bookmarks');
  });
});
