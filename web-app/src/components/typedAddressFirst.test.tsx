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

describe('typing an address that is in the history', () => {
  it('opens that address, not another page of the site', async () => {
    vi.mocked(historyDB.search).mockResolvedValue([
      entry('https://example.com/blog/2019', 'Old post'),
      entry('https://example.com/', 'Example home'),
    ]);
    const input = await type('example.com');
    await screen.findByText('Old post');
    expect(screen.getAllByText(/^Example home$|^Old post$/).map(e => e.textContent)).toEqual(['Example home', 'Old post']);
    fireEvent.keyDown(input, { key: 'Enter' });
    expect(url()).toBe('https://example.com/');
  });
});
