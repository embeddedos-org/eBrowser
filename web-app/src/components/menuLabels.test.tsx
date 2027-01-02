import { beforeEach, describe, expect, it, vi } from 'vitest';
import { render, screen } from '@testing-library/react';
import '@/i18n/config';
import BrowserMenu from './BrowserMenu';
import { useBrowserStore } from '@/store/browserStore';
import TabContextMenu from './TabContextMenu';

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

const labels = () => screen.getAllByRole('button').map(b => b.textContent ?? '');

describe('menu labels', () => {
  it('are texts in the browser menu, not translation keys', () => {
    render(<BrowserMenu onClose={vi.fn()} />);
    expect(labels().filter(l => /^\w+\.\w+/.test(l))).toEqual([]);
    expect(screen.getByText('Zoom In')).toBeInTheDocument();
    expect(screen.getByText('Developer Tools')).toBeInTheDocument();
  });

  it('are texts in the tab menu, in both states of a tab', () => {
    const tab = store().tabs[0];
    const { rerender } = render(<TabContextMenu tab={tab} x={0} y={0} onClose={vi.fn()} />);
    expect(labels()).toEqual(expect.arrayContaining(['Pin Tab', 'Mute Tab', 'Open in New Window']));
    rerender(<TabContextMenu tab={{ ...tab, isPinned: true, isMuted: true }} x={0} y={0} onClose={vi.fn()} />);
    expect(labels()).toEqual(expect.arrayContaining(['Unpin Tab', 'Unmute Tab']));
  });
});
