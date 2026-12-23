import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render, screen } from '@testing-library/react';
import '@/i18n/config';
import DownloadsPanel from './DownloadsPanel';
import { useBrowserStore } from '@/store/browserStore';
import DownloadsPage from './pages/DownloadsPage';
import { downloadDB, type DownloadItem } from '@/utils/database';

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

const item = (id: number, status: DownloadItem['status'], more: Partial<DownloadItem> = {}): DownloadItem =>
  ({ id, status, url: `https://a.test/${status}`, filename: `${status}.zip`, startedAt: new Date(), ...more });

describe('a download of an empty file', () => {
  it('has the size "0 B" in the panel', async () => {
    vi.mocked(downloadDB.getAll).mockResolvedValue([item(1, 'completed', { size: 0 })]);
    render(<DownloadsPanel />);
    expect((await screen.findByText('completed.zip')).parentElement).toHaveTextContent(/^completed.zip0 B$/);
  });

  it('has the size "0 B" on the page, and no stray "0" while it runs', async () => {
    vi.mocked(downloadDB.getAll).mockResolvedValue([item(1, 'completed', { size: 0 }), item(2, 'downloading', { size: 0 }), item(3, 'failed', { size: 0 })]);
    render(<DownloadsPage />);
    expect((await screen.findByText('completed.zip')).parentElement).toHaveTextContent(/completed0 B$/);
    expect(screen.getByText('downloading.zip').parentElement).toHaveTextContent(/downloading$/);
    expect(screen.getByText('failed.zip').parentElement).toHaveTextContent(/failed$/);
  });
});
