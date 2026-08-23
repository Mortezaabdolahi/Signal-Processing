using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using ZedGraph;

namespace ADC_Monitoring
{
    public class Uart_FrameParser
    {
        private byte[] buffer = new byte[200];
        private List<byte> bufferlist = new List<byte>();
        enum Header : byte
        {
            H_Name=0xAA,
            H_Length=0x1F,
            H_Type=0x02
        }
        public bool Uart_Parser(byte[] data, int len, out float[] parameter,out int sn)
        {
            parameter=null;
            sn = 0;
            for (int i = 0; i < len ; i++)
            {
                buffer[i] = data[i];

            }
                  for (int i = 0; i < len -3; i++)
            {
                
                if (buffer[i] == (byte)Header.H_Name && buffer[i+1] == (byte)Header.H_Length && buffer[i+2] == (byte)Header.H_Type)
                {
                    

                    parameter = new float[7];
                    sn = buffer[3];
                    int headeoffset = 4;
                    //buffer = bufferlist.ToArray();
                    for (int j = 0; j < 7; j++)
                    {
                        parameter[j] = BitConverter.ToSingle(buffer, headeoffset);
                        headeoffset += 4;

                    }
                    
                    return true;

                }
            }


            return false;

        }

    }
   
}

