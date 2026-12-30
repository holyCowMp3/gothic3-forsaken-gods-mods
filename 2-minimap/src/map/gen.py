import struct
def table(d):
    t=struct.unpack_from('<I',d,10)[0]; n=struct.unpack_from('<I',d,t+5)[0]; N=[];p=t+9
    for _ in range(n): l,=struct.unpack_from('<H',d,p); N.append(d[p+2:p+2+l].decode('latin1')); p+=2+l
    return t,N
