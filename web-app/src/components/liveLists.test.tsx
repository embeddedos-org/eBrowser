import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import BookmarksBar from './BookmarksBar';
import Sidebar from './Sidebar';
import { bookmarkDB, db, historyDB } from '@/utils/database';
import { useBrowserStore } from '@/store/browserStore';

const initial = useBrowserStore.getState();
const store = () => useBrowserStore.getState();

beforeEach(() => {
  localStorage.clear();
  useBrowserStore.setState(initial, true);
  store().setActiveTab(store().tabs[0].id);
});

const page = { url: 'https://a.test/', title: 'Page A' };

describe('lists that are already on screen', () => {
  beforeEach(() => { vi.restoreAllMocks(); });

  it('show a new bookmark, and remove a deleted one', async () => {
    const getAll = vi.spyOn(bookmarkDB, 'getAll').mockResolvedValue([]);
    vi.spyOn(db.bookmarks, 'add').mockResolvedValue(1 as never);
    vi.spyOn(db.bookmarks, 'delete').mockResolvedValue(undefined as never);
    store().setSidebarPanel('bookmarks');
    render(<><BookmarksBar /><Sidebar /></>);
    await screen.findByText('No bookmarks yet');

    getAll.mockResolvedValue([{ ...page, id: 1, createdAt: new Date() }]);
    await act(async () => { await bookmarkDB.add(page); });
    await waitFor(() => expect(screen.getAllByText('Page A')).toHaveLength(2));

    getAll.mockResolvedValue([]);
    await act(async () => { await bookmarkDB.delete(1); });
    await waitFor(() => expect(screen.queryByText('Page A')).toBeNull());
  });

  it('show a page that was just visited', async () => {
    const getRecent = vi.spyOn(historyDB, 'getRecent').mockResolvedValue([]);
    vi.spyOn(db.history, 'where').mockReturnValue({ equals: () => ({ first: async () => undefined }) } as never);
    vi.spyOn(db.history, 'add').mockResolvedValue(1 as never);
    store().setSidebarPanel('history');
    render(<Sidebar />);
    await screen.findByText('No history yet');

    getRecent.mockResolvedValue([{ ...page, id: 1, visitedAt: new Date(), visitCount: 1 }]);
    await act(async () => { await historyDB.add(page.url, page.title); });
    expect(await screen.findByText('Page A')).toBeInTheDocument();
  });
});
