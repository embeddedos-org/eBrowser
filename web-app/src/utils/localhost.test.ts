import { describe, expect, it } from 'vitest';
import { normalizeInput } from './url';

describe('localhost without a port', () => {
  it('is opened as an address', () => {
    expect(normalizeInput('localhost')).toBe('http://localhost/');
    expect(normalizeInput('localhost/admin?x=1')).toBe('http://localhost/admin?x=1');
  });

  it('does not affect other words', () => {
    expect(normalizeInput('localhosting')).toContain('/search?q=localhosting');
    expect(normalizeInput('localhost not working')).toContain('/search?q=localhost');
  });
});
