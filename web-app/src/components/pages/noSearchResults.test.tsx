import { beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import HistoryPage from './HistoryPage';
import { useBrowserStore } from '@/store/browserStore';
import BookmarksPage from './BookmarksPage';
import PasswordsPage from './PasswordsPage';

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

const search = (placeholder: string) => fireEvent.change(screen.getByPlaceholderText(placeholder), { target: { value: 'zzz' } });

describe('a search without results', () => {
  it('does not say that the history is empty', async () => {
    render(<HistoryPage />);
    await screen.findByText('No browsing history');
    search('Search History');
    expect(await screen.findByText('No results found')).toBeInTheDocument();
  });

  it('does not say that there are no bookmarks', async () => {
    render(<BookmarksPage />);
    await screen.findByText('No bookmarks yet');
    search('Search Bookmarks');
    expect(await screen.findByText('No results found')).toBeInTheDocument();
  });

  it('does not say that there are no passwords', async () => {
    render(<PasswordsPage />);
    fireEvent.change(screen.getByPlaceholderText('Enter PIN'), { target: { value: '1234' } });
    fireEvent.click(screen.getByText('Unlock Vault'));
    await screen.findByText('No saved passwords');
    search('Search passwords...');
    expect(screen.getByText('No results found')).toBeInTheDocument();
  });
});
