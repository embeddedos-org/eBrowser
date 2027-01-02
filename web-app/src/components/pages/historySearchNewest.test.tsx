import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import '@/i18n/config';
import HistoryPage from './HistoryPage';
import { db, historyDB, type HistoryEntry } from '@/utils/database';

// 30 visits, oldest first, as they are stored
const visits: HistoryEntry[] = Array.from({ length: 30 }, (_, i) => ({
  id: i + 1, url: `https://a.test/${i + 1}`, title: `Visit ${i + 1}`, visitedAt: new Date(2024, 0, i + 1), visitCount: 1,
}));

const collection = (rows: HistoryEntry[]) => ({
  reverse: () => collection([...rows].reverse()),
  filter: (test: (h: HistoryEntry) => boolean) => collection(rows.filter(test)),
  limit: (n: number) => collection(rows.slice(0, n)),
  toArray: async () => rows,
});

beforeEach(() => {
  vi.spyOn(db.history, 'orderBy').mockImplementation(() => collection(visits) as never);
  vi.spyOn(db.history, 'filter').mockImplementation(test => collection(visits.filter(test)) as never);
});
afterEach(() => { vi.restoreAllMocks(); });

describe('searching the history', () => {
  it('returns the newest matches first', async () => {
    const found = await historyDB.search('a.test');
    expect(found).toHaveLength(20);
    expect(found[0].title).toBe('Visit 30');
  });

  it('shows more than 20 matches on the history page', async () => {
    render(<HistoryPage />);
    fireEvent.change(screen.getByPlaceholderText('Search History'), { target: { value: 'visit' } });
    await waitFor(() => expect(screen.getAllByText(/^Visit \d+$/)).toHaveLength(30));
  });
});
