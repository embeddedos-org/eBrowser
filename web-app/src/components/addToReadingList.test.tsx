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
    expect(readingListDB.add).toHaveBeenCalledWith({ url: 'https://a.test/article', title: 'Article', favicon: 'https://a.test/icon.png' });
  });

  it('does not add a page twice', async () => {
    vi.mocked(readingListDB.getAll).mockResolvedValue([{ id: 1, url: 'https://a.test/', title: 'A', addedAt: new Date(), isRead: false }]);
    store().navigateTo('https://a.test/');
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'info' }]));
    expect(readingListDB.add).not.toHaveBeenCalled();
  });

  it('explains that an internal page cannot be saved', async () => {
    add();
    await waitFor(() => expect(store().toasts).toMatchObject([{ type: 'warning' }]));
    expect(readingListDB.add).not.toHaveBeenCalled();
  });
});
