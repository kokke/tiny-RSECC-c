MAX8 = (2**8) - 1
MAX16 = (2**16) - 1
MAX32 = (2**32) - 1
MAX64 = (2**64) - 1


# lfsrN: multiply by a^-1 in GF(2^N), same fields as model_impl_dec.py
def lfsr64(x: int) -> int:
    return ((x >> 1) ^ (-(x & 1) & 0xD800000000000000)) & MAX64  # 0x1B000000000000001 >> 1

def lfsr32(x):
    return ((x >> 1) ^ (-(x&1) & 0x80200003)) & MAX32  # 0x100400007 >> 1

def lfsr16(x):
    return ((x >> 1) ^ (-(x&1) & 0x8805)) & MAX16  # 0x1100B >> 1

def lfsr8(x):  # 0x11D >> 1
    return ((x >> 1) ^ (-(x&1) & 0x8E)) & MAX8



def encode8(data):  return compute(data, lfsr8)
def encode16(data): return compute(data, lfsr16)
def encode32(data): return compute(data, lfsr32)
def encode64(data): return compute(data, lfsr64)

def compute(data, lfsr):
    c0, c1 = 0, 0
    for d in data:
        c0 ^= d
        c1 = lfsr(c1 ^ d)
    return c0, c1



def decode_generic(data, c0, c1, lfsr_func):
    s0, s1 = compute(data, lfsr_func)
    s0 ^= c0
    s1 ^= c1
    if s0 != 0 and s1 != 0:
        # An error e at index i gives s0 = e, s1 = lfsr^(n-i)(e)
        t = s0
        for err_idx in reversed(range(len(data))):
            t = lfsr_func(t)
            if t == s1:
                ret = list(data)
                ret[err_idx] ^= s0
                return err_idx, ret
        return -2, None
    elif (s0 != 0 or s1 != 0):
        # Only one nonzero syndrome: error in c0 or c1 (index as if appended)
        return len(data) + (s1 != 0), data
    else:
        return 0, data



def decode8(data, c0, c1):  return decode_generic(data, c0, c1, lfsr8)
def decode16(data, c0, c1): return decode_generic(data, c0, c1, lfsr16)
def decode32(data, c0, c1): return decode_generic(data, c0, c1, lfsr32)
def decode64(data, c0, c1): return decode_generic(data, c0, c1, lfsr64)




def permute8(arr, pattern = None, idx = None):
    a = list(arr[:])
    if idx is None:
        idx = random.choice(range(len(a)))
    if pattern is None:
        pattern = MAX8
    a[idx] = a[idx] ^ pattern
    return bytes(a)

def permute16(arr, pattern = None, idx = None):
    a = list(arr[:])
    if idx is None:
        idx = random.choice(range(len(a)))
    if pattern is None:
        pattern = MAX16
    a[idx] = a[idx] ^ pattern
    return array.array("H", a)

def permute32(arr, pattern = None, idx = None):
    a = list(arr[:])
    if idx is None:
        idx = random.choice(range(len(a)))
    if pattern is None:
        pattern = MAX32
    a[idx] = a[idx] ^ pattern
    return array.array("L", a)

def permute64(arr, pattern = None, idx = None):
    a = list(arr[:])
    if idx is None:
        idx = random.choice(range(len(a)))
    if pattern is None:
        pattern = MAX64
    a[idx] = a[idx] ^ pattern
    return array.array("Q", a)



def testu8(u8s=None):
    if u8s is None:
        u8s = random.randbytes(8)
    c0,c1 = encode8(u8s)
    bit_pattern = random.getrandbits(8)
    x = permute8(u8s, pattern = bit_pattern)
    r, out_ = decode8(x, c0, c1)
    assert r >= 0, "failed to recover 1 byte - pattern = %.02x" % bit_pattern
    assert list(out_) == list(u8s), "Expected [%s] but got [%s]" % (out_, list(u8s))

def testu16(u8s=None):
    if u8s is None:
        u8s = random.randbytes(8*2)
    u16s = array.array("H", u8s)
    c0,c1 = encode16(u16s)
    bit_pattern = random.getrandbits(16)
    x = permute16(u16s, pattern = bit_pattern)
    r, out_ = decode16(x, c0, c1)
    assert r >= 0, "failed to recover 1-2 bytes - pattern = %.04x" % bit_pattern
    assert list(out_) == u16s.tolist(), "Expected [%s] but got [%s]" % (out_, list(u16s))

def testu32(u8s=None):
    if u8s is None:
        u8s = random.randbytes(8*4)
    u32s = array.array("L", u8s)
    c0,c1 = encode32(u32s)
    bit_pattern = random.getrandbits(32)
    x = permute32(u32s, pattern = bit_pattern)
    r, out_ = decode32(x, c0, c1)
    assert r >= 0, "failed to recover 1-4 bytes - pattern = %.08x" % bit_pattern
    assert list(out_) == u32s.tolist(), "Expected [%s] but got [%s]" % (out_, list(u32s))

def testu64(u8s=None):
    if u8s is None:
        u8s = random.randbytes(8*4)
    u64s = array.array("Q", u8s)
    c0,c1 = encode64(u64s)
    bit_pattern = random.getrandbits(64)
    x = permute64(u64s, pattern = bit_pattern)
    r, out_ = decode64(x, c0, c1)
    assert r >= 0, "failed to recover 1-8 bytes - pattern = %.16x" % bit_pattern
    assert list(out_) == u64s.tolist(), "Expected [%s] but got [%s]" % (out_, list(u64s))



def test_check(encode, decode, bits):
    data = [random.getrandbits(bits) for _ in range(8)]
    c = list(encode(data))
    k = random.randint(0, 1)
    c[k] ^= random.randrange(1, 1 << bits)
    r, out_ = decode(data, c[0], c[1])
    assert r == len(data) + k, "failed to locate error in c%d" % k
    assert list(out_) == data



import array
import random
from tqdm import tqdm as progress


testu8(bytes("hej mor!", "utf-8"))
testu16(bytes("hej mor!", "utf-8"))
testu32(bytes("hej mor!", "utf-8"))
testu64(bytes("hej mor!", "utf-8"))

for i in progress(range(1000000)):
    testu8()
    testu16()
    testu32()
    testu64()
    test_check(encode8, decode8, 8)
    test_check(encode16, decode16, 16)
    test_check(encode32, decode32, 32)
    test_check(encode64, decode64, 64)

