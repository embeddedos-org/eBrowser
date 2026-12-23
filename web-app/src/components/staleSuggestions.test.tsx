import { beforeEach, describe, expect, it, vi } from 'vitest';
import { act, fireEvent, render, screen } from '@testing-library/react';
import '@/i18n/config';
import Toolbar from './Toolbar';
import { useBrowserStore } from '@/store/browserStore';
import { historyDB } from '@/utils/database';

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

async function type(value: string) {
  render(<Toolbar />);
  const input = document.getElementById('address-bar-input') as HTMLInputElement;
  act(() => input.focus());
  fireEvent.change(input, { target: { value } });
  return input;
}
const url = () => store().getActiveTab()?.url;
const entry = (address: string, title: string) => ({ url: address, title, visitedAt: new Date(), visitCount: 1 });

describe('suggestions for an earlier text', () => {
  it('are not opened by Enter', async () => {
    vi.mocked(historyDB.getRecent).mockResolvedValue([entry('https://recent.test/', 'Recent page')]);
    const input = await type('');
    await screen.findByText('Recent page');
    // Faster than the 100 ms delay of the suggestions
    fireEvent.change(input, { target: { value: 'example.com' } });
    fireEvent.keyDown(input, { key: 'Enter' });
    expect(url()).toBe('https://example.com/');
  });

  it('do not replace newer suggestions when they arrive late', async () => {
    let answerOld: (h: ReturnType<typeof entry>[]) => void = () => {};
    vi.mocked(historyDB.search).mockImplementation((q: string) =>
      q === 'old' ? new Promise(r => { answerOld = r; }) : Promise.resolve([entry('https://new.test/', 'New page')]) as never);
    const input = await type('old');
    await vi.waitFor(() => expect(historyDB.search).toHaveBeenCalledWith('old'));
    fireEvent.change(input, { target: { value: 'new' } });
    await screen.findByText('New page');
    await act(async () => answerOld([entry('https://old.test/', 'Old page')]));
    expect(screen.queryByText('Old page')).toBeNull();
    expect(screen.getByText('New page')).toBeInTheDocument();
  });
});
