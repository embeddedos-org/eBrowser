import { afterEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import NotesPage from './NotesPage';
import { db } from '@/utils/database';

const note = { id: 1, title: 'Shopping', content: 'Milk', createdAt: new Date(2024, 0, 1), updatedAt: new Date(2024, 0, 2) };

afterEach(() => { vi.restoreAllMocks(); });

describe('deleting a note', () => {
  it('closes its editor', async () => {
    vi.spyOn(db.notes, 'orderBy').mockReturnValue({ reverse: () => ({ toArray: async () => [note] }) } as never);
    const remove = vi.spyOn(db.notes, 'delete').mockResolvedValue(undefined as never);
    render(<NotesPage />);
    fireEvent.click(await screen.findByText('Shopping'));
    // The delete button is between Save and Close
    fireEvent.click(screen.getByText('Save').nextElementSibling!);
    await waitFor(() => expect(remove).toHaveBeenCalledWith(1));
    await waitFor(() => expect(screen.queryByDisplayValue('Milk')).toBeNull());
    expect(screen.getByText('Select a note or create a new one')).toBeInTheDocument();
  });
});
