import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render, screen } from '@testing-library/react';
import '@/i18n/config';
import DownloadsPanel from './DownloadsPanel';
import { useBrowserStore } from '@/store/browserStore';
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

describe('downloads panel', () => {
  it('shows a turning sign only for a download that is running', async () => {
    const states = ['downloading', 'paused', 'cancelled', 'pending', 'completed', 'failed'] as const;
    vi.mocked(downloadDB.getAll).mockResolvedValue(states.map((status, i) => item(i + 1, status)));
    render(<DownloadsPanel />);
    await screen.findByText('paused.zip');
    const running = states.filter(status => screen.getByText(`${status}.zip`).parentElement!.parentElement!.querySelector('.animate-spin'));
    expect(running).toEqual(['downloading']);
  });
});
