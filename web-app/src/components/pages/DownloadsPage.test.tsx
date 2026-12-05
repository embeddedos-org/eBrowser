import { beforeEach, describe, expect, it, vi } from 'vitest';
import type { ReactNode } from 'react';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';

type MockFn = { mockResolvedValue: (value: unknown) => void };

vi.mock('@/utils/database', () => ({
  downloadDB: {
    getAll: vi.fn(),
    clearCompleted: vi.fn(),
    delete: vi.fn(),
  },
}));

vi.mock('react-i18next', () => ({
  useTranslation: () => ({ t: (k: string) => k }),
}));

vi.mock('framer-motion', () => ({
  motion: {
    div: ({ children, ...props }: { children?: ReactNode; [key: string]: unknown }) => (
      <div {...props}>{children}</div>
    ),
  },
  AnimatePresence: ({ children }: { children?: ReactNode }) => <>{children}</>,
}));

vi.mock('lucide-react', () => {
  const icon = ({ children, ...props }: { children?: ReactNode; [key: string]: unknown }) => (
    <span {...props}>{children}</span>
  );
  return {
    Download: icon, Trash2: icon, FolderOpen: icon, X: icon,
    CheckCircle: icon, AlertCircle: icon, Pause: icon, RefreshCw: icon,
  };
});

import { downloadDB } from '@/utils/database';
import DownloadsPage from './DownloadsPage';

const MOCK_DOWNLOADS = [
  { id: 1, url: 'https://example.com/a.zip', filename: 'a.zip', status: 'completed' as const, totalBytes: 100, receivedBytes: 100, startedAt: new Date() },
  { id: 2, url: 'https://example.com/b.zip', filename: 'b.zip', status: 'paused' as const, totalBytes: 200, receivedBytes: 50, startedAt: new Date() },
  { id: 3, url: 'https://example.com/c.zip', filename: 'c.zip', status: 'downloading' as const, totalBytes: 300, receivedBytes: 100, startedAt: new Date() },
  { id: 4, url: 'https://example.com/d.zip', filename: 'd.zip', status: 'pending' as const, totalBytes: 0, receivedBytes: 0, startedAt: new Date() },
  { id: 5, url: 'https://example.com/e.zip', filename: 'e.zip', status: 'failed' as const, totalBytes: 100, receivedBytes: 10, startedAt: new Date() },
];

describe('DownloadsPage', () => {
  beforeEach(() => {
    vi.clearAllMocks();
    (downloadDB.getAll as unknown as MockFn).mockResolvedValue([...MOCK_DOWNLOADS]);
    (downloadDB.clearCompleted as unknown as MockFn).mockResolvedValue(undefined);
  });

  it('keeps paused downloads visible after clearing completed', async () => {
    render(<DownloadsPage />);

    await waitFor(() => {
      expect(screen.getByText('b.zip')).toBeDefined();
    });

    const clearBtn = screen.getByText('downloads.clearAll');
    fireEvent.click(clearBtn);

    await waitFor(() => {
      // paused item must still be visible
      expect(screen.getByText('b.zip')).toBeDefined();
      // downloading and pending must still be visible
      expect(screen.getByText('c.zip')).toBeDefined();
      expect(screen.getByText('d.zip')).toBeDefined();
      // completed and failed should be gone
      expect(screen.queryByText('a.zip')).toBeNull();
      expect(screen.queryByText('e.zip')).toBeNull();
    });
  });
});
