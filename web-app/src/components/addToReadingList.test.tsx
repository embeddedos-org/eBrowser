import { beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import TabContextMenu from './TabContextMenu';
import { useBrowserStore } from '@/store/browserStore';
import { readingListDB } from '@/utils/database';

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
  readingListDB: { getAll: vi.fn(async () => []), addIfNew: vi.fn(async () => true) },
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

const add = () => {
  render(<TabContextMenu tab={store().getActiveTab()!} x={0} y={0} onClose={vi.fn()} />);
  fireEvent.click(screen.getByText('Add to Reading List'));
};

describe('Add to Reading List', () => {
  beforeEach(() => { vi.clearAllMocks(); });

  it('saves the page of the tab', async () => {
    store().navigateTo('https://a.test/article');
    store().updateTab(store().activeTabId!, { title: 'Article', favicon: 'https://a.test/icon.png' });
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'success' }]));
    // without the icon, whose address is a lookup at Google
    expect(readingListDB.addIfNew).toHaveBeenCalledWith({ url: 'https://a.test/article', title: 'Article' });
  });

  it('says that a page saved from an Incognito tab stays in the list', async () => {
    store().navigateTo('https://a.test/');
    store().updateTab(store().activeTabId!, { isIncognito: true });
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'success', message: expect.stringContaining('Incognito') }]));
  });

  it('says that the page was not saved when the database fails', async () => {
    vi.mocked(readingListDB.addIfNew).mockRejectedValueOnce(new Error('QuotaExceededError'));
    store().navigateTo('https://a.test/');
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'error' }]));
  });

  it('says that a page is already in the list', async () => {
    vi.mocked(readingListDB.addIfNew).mockResolvedValueOnce(false);
    store().navigateTo('https://a.test/');
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'info' }]));
  });

  it('explains that an internal page cannot be saved', async () => {
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'warning' }]));
    expect(readingListDB.addIfNew).not.toHaveBeenCalled();
  });
});
