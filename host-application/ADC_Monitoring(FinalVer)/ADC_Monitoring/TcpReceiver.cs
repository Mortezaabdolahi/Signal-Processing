using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;

namespace ADC_Monitoring
{
    public class FrameParser
    {
        private const byte Header_Main = 0x7B;
        private const byte Header_Length = 0x64;
        private const byte Header_Type = 0x01;
        private byte[]buffer=new byte[4096];
        private int index = 0;
        private List<byte> bufferlist=new List<byte>();

        public bool AddBytes(byte[] data, int len, out ushort[] samples)
        {
            samples = null;
            for (int i = 0; i < len; i++)
            {
               bufferlist.Add(data[i]);

            }
            while (true)
            {
                if (bufferlist.Count < 3) return false;

                if (bufferlist[0] != Header_Main)
                {
                    bufferlist.RemoveAt(0);
                    continue;
                }
                if (bufferlist.Count < 3) return false;

                if (bufferlist[2] != Header_Type)
                {
                    bufferlist.RemoveAt(0);
                    continue;
                }
                byte length = bufferlist[1];
                int frameLen = 3 + length * 2;

                if (bufferlist.Count < frameLen) return false;

                samples = new ushort[length];
                //Console.WriteLine($"[Receive:] {bufferlist[1]}");
                int OffSet = 3;
                //samples[0] = (ushort)((bufferlist[3]) | bufferlist[4] << 8);
                for (int j = 0; j < bufferlist[1]; j++)
                {
                    samples[j] = (ushort)((bufferlist[OffSet]) | bufferlist[OffSet + 1] << 8);
                    // Console.WriteLine($"[Receive:] {samples[j]}");
                    OffSet += 2;
                }
                bufferlist.RemoveRange(0, frameLen);
                return true;


            }
        }
    }
}
