import { beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import BookmarksPage from './BookmarksPage';
import { useBrowserStore } from '@/store/browserStore';
import { bookmarkDB } from '@/utils/database';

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

async function edit(url: string) {
  vi.clearAllMocks();
  vi.mocked(bookmarkDB.getAll).mockResolvedValue([{ id: 1, url: 'https://a.test/', title: 'A', createdAt: new Date() }]);
  render(<BookmarksPage />);
  fireEvent.click(await screen.findByTitle('Edit Bookmark'));
  fireEvent.change(screen.getByLabelText('Bookmark URL'), { target: { value: url } });
  fireEvent.click(screen.getByText('Save'));
}

describe('editing the address of a bookmark', () => {
  it('adds the missing https://', async () => {
    await edit('example.com/docs');
    await waitFor(() => expect(bookmarkDB.update).toHaveBeenCalledWith(1, { title: 'A', url: 'https://example.com/docs' }));
  });

  it('refuses text that is not an address', async () => {
    await edit('not an address');
    expect(bookmarkDB.update).not.toHaveBeenCalled();
    expect(store().toasts).toMatchObject([{ type: 'error' }]);
    expect(screen.getByLabelText('Bookmark URL')).toHaveValue('not an address');
  });
});
