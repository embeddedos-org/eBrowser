import { afterEach, describe, expect, it, vi } from 'vitest';
import { render, screen } from '@testing-library/react';
import NotesPage from './NotesPage';
import { db } from '@/utils/database';

const note = { id: 1, title: 'Shopping', content: 'Milk', createdAt: new Date(2024, 0, 1), updatedAt: new Date(2024, 0, 2) };

afterEach(() => { vi.restoreAllMocks(); });

describe('the list of notes', () => {
  it('is sorted by a field that the database has an index for', async () => {
    // jsdom has no IndexedDB. Dexie rejects orderBy() on a field without an index.
    vi.spyOn(db.notes, 'orderBy').mockImplementation(index => {
      const indexed = String(index) in db.notes.schema.idxByName;
      return { reverse: () => ({ toArray: async () => (indexed ? [note] : []) }) } as never;
    });
    render(<NotesPage />);
    expect(await screen.findByText('Shopping')).toBeInTheDocument();
  });
});
