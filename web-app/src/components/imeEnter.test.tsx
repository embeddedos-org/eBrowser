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

describe('Enter that confirms Japanese, Chinese or Korean input', () => {
  it('does not open a page before the suggestions are loaded', async () => {
    const input = await type('てんき');
    fireEvent.keyDown(input, { key: 'Enter', isComposing: true });
    expect(url()).toBe('about:newtab');
    fireEvent.keyDown(input, { key: 'Enter' });
    expect(url()).toContain('/search?q=');
  });

  it('does not open a suggestion', async () => {
    vi.mocked(historyDB.search).mockResolvedValue([entry('https://weather.test/', '天気')]);
    const input = await type('てんき');
    await screen.findByText('天気');
    fireEvent.keyDown(input, { key: 'Enter', isComposing: true });
    expect(url()).toBe('about:newtab');
  });
});
