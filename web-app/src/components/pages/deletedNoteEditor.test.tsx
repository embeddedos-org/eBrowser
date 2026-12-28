import { afterEach, beforeEach, describe, expect, it, vi } from 'vitest';
import { fireEvent, render, screen, waitFor } from '@testing-library/react';
import NotesPage from './NotesPage';
import { db } from '@/utils/database';

const note = { id: 1, title: 'Shopping', content: 'Milk', createdAt: new Date(2024, 0, 1), updatedAt: new Date(2024, 0, 2) };
const noEditor = 'Select a note or create a new one';

const setTitle = (value: string) => fireEvent.change(screen.getByPlaceholderText('Note title...'), { target: { value } });
const setContent = (value: string) => fireEvent.change(screen.getByPlaceholderText('Start writing...'), { target: { value } });
const save = () => fireEvent.click(screen.getByText('Save'));
// Close is the last button of the bar that Save is in
const close = () => fireEvent.click(screen.getByText('Save').parentElement!.lastElementChild!);

function stored(notes: typeof note[]) {
  vi.spyOn(db.notes, 'orderBy').mockReturnValue({ reverse: () => ({ toArray: async () => notes }) } as never);
}

beforeEach(() => stored([note]));
afterEach(() => { vi.restoreAllMocks(); });

describe('deleting a note', () => {
  it('closes its editor', async () => {
    const remove = vi.spyOn(db.notes, 'delete').mockResolvedValue(undefined as never);
    render(<NotesPage />);
    fireEvent.click(await screen.findByText('Shopping'));
    // The delete button is between Save and Close
    fireEvent.click(screen.getByText('Save').nextElementSibling!);
    await waitFor(() => expect(remove).toHaveBeenCalledWith(1));
    await waitFor(() => expect(screen.queryByDisplayValue('Milk')).toBeNull());
    expect(screen.getByText(noEditor)).toBeInTheDocument();
    expect(screen.queryByText('Shopping')).toBeNull();
    expect(screen.getByText('No notes yet')).toBeInTheDocument();
  });
});

describe('writing a note', () => {
  it('stores a new note and puts it first in the list', async () => {
    const add = vi.spyOn(db.notes, 'add').mockResolvedValue(2 as never);
    const update = vi.spyOn(db.notes, 'update');
    render(<NotesPage />);
    await screen.findByText('Shopping');
    fireEvent.click(screen.getByText('New Note'));
    // A note that is not stored yet cannot be deleted: Save is next to Close
    expect(screen.getByText('Save').parentElement!.querySelectorAll('button')).toHaveLength(2);
    setTitle('Ideas');
    setContent('Write tests');
    save();
    await screen.findByText(noEditor);
    expect(add).toHaveBeenCalledTimes(1);
    expect(add).toHaveBeenCalledWith(expect.objectContaining({ title: 'Ideas', content: 'Write tests' }));
    expect(update).not.toHaveBeenCalled();
    const [first, second] = [screen.getByText('Ideas'), screen.getByText('Shopping')];
    expect(first.compareDocumentPosition(second) & Node.DOCUMENT_POSITION_FOLLOWING).toBeTruthy();
  });

  it('gives a stored note its id, so that it can be edited again', async () => {
    vi.spyOn(db.notes, 'add').mockResolvedValue(2 as never);
    const update = vi.spyOn(db.notes, 'update').mockResolvedValue(1 as never);
    stored([]);
    render(<NotesPage />);
    // The plus button next to the heading does the same as New Note
    fireEvent.click((await screen.findByText('Notes')).nextElementSibling!);
    setContent('Draft');
    save();
    fireEvent.click(await screen.findByText('Untitled'));
    setTitle('Named');
    save();
    await screen.findByText('Named');
    expect(update).toHaveBeenCalledWith(2, expect.objectContaining({ title: 'Named', content: 'Draft' }));
  });

  it('changes the note that is open and no other', async () => {
    stored([note, { ...note, id: 5, title: 'Books', content: 'Dune' }]);
    const add = vi.spyOn(db.notes, 'add');
    const update = vi.spyOn(db.notes, 'update').mockResolvedValue(1 as never);
    render(<NotesPage />);
    fireEvent.click(await screen.findByText('Shopping'));
    setContent('Milk and bread');
    save();
    await screen.findByText(noEditor);
    expect(update).toHaveBeenCalledTimes(1);
    expect(update).toHaveBeenCalledWith(1, expect.objectContaining({ title: 'Shopping', content: 'Milk and bread' }));
    expect(update.mock.calls[0][1]).toHaveProperty('updatedAt', expect.any(Date));
    expect(add).not.toHaveBeenCalled();
    expect(screen.getByText('Milk and bread')).toBeInTheDocument();
    expect(screen.getByText('Dune')).toBeInTheDocument();
  });

  it('drops the changes when the editor is closed', async () => {
    const update = vi.spyOn(db.notes, 'update');
    render(<NotesPage />);
    fireEvent.click(await screen.findByText('Shopping'));
    setContent('Oops');
    close();
    expect(screen.getByText(noEditor)).toBeInTheDocument();
    expect(update).not.toHaveBeenCalled();
    fireEvent.click(screen.getByText('Shopping'));
    expect(screen.getByDisplayValue('Milk')).toBeInTheDocument();
  });
});
