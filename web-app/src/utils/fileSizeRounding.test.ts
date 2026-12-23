import { describe, expect, it } from 'vitest';
import { getReadableFileSize } from './url';

describe('getReadableFileSize just below a unit', () => {
  it('moves to the next unit when rounding reaches 1024', () => {
    expect(getReadableFileSize(1024 * 1024 - 1)).toBe('1 MB');
    expect(getReadableFileSize(1024 ** 3 - 1)).toBe('1 GB');
  });

  it('keeps the unit when rounding stays below 1024', () => {
    expect(getReadableFileSize(1023 * 1024)).toBe('1023 KB');
  });
});
