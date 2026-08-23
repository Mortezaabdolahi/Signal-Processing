using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using System.Net;
using System.Net.Sockets;
using System.Threading;
using System.IO;
using System.IO.Ports;
using ZedGraph;
using System.Security.Cryptography;
using System.Runtime.InteropServices.ComTypes;
using ADC_Monitoring.Properties;
using System.Timers;
using System.Collections.Concurrent;

namespace ADC_Monitoring
{

    //public static class Global
    //{
    //    //public static ConnectionSettings Settings { get; set; } = new ConnectionSettings();
        
    //}


    public partial class Form1 : Form
    {
        private TcpListener server;
        private Thread ReceiverThread = null;
        private Thread Receiver_Serial_Thread = null;
        private Thread File_Thread = null;
        private bool SerialIsRuning = false;
        private bool isRuning = false;
        private bool isSaveing = false;
        TcpClient client;
        NetworkStream stream;
        int batchNum = 0;
        int batchupdate = 0;
        int TimeDomain = 0;
        RollingPointPairList graph_buffer = new RollingPointPairList(2000);
        LineItem curve;
        int x = 50;
        string buffer;
        Point lastpoint;
        int btnSCount = 0;
        int btnTCount = 0;
        int bsc = 0;
        private Uart_FrameParser parser = new Uart_FrameParser();
        FormSettings _FormSettings = new FormSettings();
        DialogResult result;
        private StreamWriter Writer = null;
        ConcurrentQueue<ushort>SaveQueue = new ConcurrentQueue<ushort>();
      
        ushort value;
        struct AdcParams
        {
            public float Frequency;
            public float Vmax;
            public float Vmin;
            public float Vpp;
            public float DutyCycle;
            public float RiseTime_us;
            public float FallTime_us;
            public int s;

        }


        public Form1()
        {
            InitializeComponent();
            InitZedgragh();
            


        }
       

        private void InitZedgragh()
        {



            GraphPane pane = zedGraphControl1.GraphPane;
            pane.Title.Text = "STM32 Signal Viewer";
            pane.XAxis.Title.Text = "Sample";
            pane.YAxis.Title.Text = "ADC Value";
            curve = pane.AddCurve("Signal", graph_buffer, Color.Red, SymbolType.None);
           // curve.Line.StepType = StepType.ForwardStep;
            
            pane.Fill = new ZedGraph.Fill(Color.Black, Color.Beige, 45.0f);
            pane.Chart.Fill = new Fill(Color.Black);
            pane.XAxis.MajorGrid.IsVisible = true;
            pane.YAxis.MajorGrid.IsVisible = true;

            pane.XAxis.MajorGrid.Color = Color.DarkGreen;
            pane.YAxis.MajorGrid.Color = Color.DarkGreen;

            pane.XAxis.MajorGrid.DashOn = 5;
            pane.XAxis.MajorGrid.DashOff = 5;
            pane.YAxis.MajorGrid.DashOn = 5;
            pane.YAxis.MajorGrid.DashOff = 5;

            pane.XAxis.Color = Color.DarkGreen;
            pane.YAxis.Color = Color.DarkGreen;

            pane.Title.FontSpec.FontColor = Color.DarkGreen;
            pane.XAxis.Title.FontSpec.FontColor = Color.DarkGreen;
            pane.YAxis.Title.FontSpec.FontColor = Color.DarkGreen;

            pane.XAxis.Scale.FontSpec.FontColor = Color.DarkGreen;
            pane.YAxis.Scale.FontSpec.FontColor = Color.DarkGreen;

            pane.Border.IsVisible = true;


            pane.XAxis.Scale.Min = 0;
            pane.XAxis.Scale.Max = 2000;
            pane.YAxis.Scale.Min = 0;
            pane.YAxis.Scale.Max = 4098;

            if(radio_pulse.Checked)
            {
                curve.Line.StepType = StepType.ForwardStep;
            }

            zedGraphControl1.AxisChange();


        }
        public void ShowPulse(ushort[] samples)
        {
            GraphPane pane = zedGraphControl1.GraphPane;
            pane.CurveList.Clear();
            PointPairList ppl = new PointPairList();
            for (int i = 0; i < samples.Length; i++)
            {
                ppl.Add(i, samples[i]);

            }
            pane.AddCurve("Pulse", ppl, Color.Brown, SymbolType.None);
            pane.XAxis.Scale.Max = samples.Length;
            pane.XAxis.Scale.Min = 0;
            zedGraphControl1.AxisChange();
            zedGraphControl1.Invalidate();

        }
        private void Update_Graph()
        {
          
            zedGraphControl1.AxisChange();
            zedGraphControl1.Invalidate();

        }



        private void btnListen_Click(object sender, EventArgs e)
        {
            btnTCount++;
            if(btnTCount==1)
            {
                if (!isRuning)
                {
                    try
                    {
                        IPAddress localAddr = IPAddress.Parse(_FormSettings.ServerIP);
                        int Port = _FormSettings.TcpPort;
                        server = new TcpListener(localAddr, Port);
                        server.Start();
                        isRuning = true;
                        Console.WriteLine($"[Server Listening on] {localAddr}:{Port}...");
                        ReceiverThread = new Thread(ServerLoop);
                        ReceiverThread.IsBackground = true;
                        ReceiverThread.Start();
                        btnListen.Text = "Client Connected";
                        this.btnListen.BackColor = System.Drawing.Color.Chartreuse;
                    }
                    catch { MessageBox.Show( "Please set the network and serial settings","Warning", MessageBoxButtons.OK, MessageBoxIcon.Warning); }
                  
                }
                else
                {
                    stopServer();
                }

            }
            if(btnTCount==2)
            {
               
                stopServer();
            }
           



        }
        private void stopServer()
        {
            isRuning = false;
            btnTCount = 0;
            btnListen.Text = "Clt Disconnected";
            this.btnListen.BackColor = System.Drawing.Color.Red;
            try { server?.Stop(); } catch { }
            try { stream?.Close(); } catch { }
            try { client?.Close(); } catch { }

            if (ReceiverThread != null && ReceiverThread.IsAlive)
            {
                ReceiverThread.Abort();

            }
        }
        private void ServerLoop()
        {
            while (isRuning)
            {
                try
                {
                    client = server.AcceptTcpClient();
                    Console.WriteLine($"[Server] Client Connected");
                    
                    stream = client.GetStream();
                    FrameParser pareser = new FrameParser();
                    byte[] buffer = new byte[4096];
                    int bytesRead;

                    while (isRuning && (bytesRead = stream.Read(buffer, 0, buffer.Length)) != 0)
                    {

                        
                        if (pareser.AddBytes(buffer, bytesRead, out ushort[] ADC_IN0))
                        {

                            for (int i = 0; i < ADC_IN0.Length; i++)
                            {
                                Console.WriteLine($"[Receive:{TimeDomain}] {ADC_IN0[i]}");
                                graph_buffer.Add(TimeDomain++, ADC_IN0[i]);
                                value= ADC_IN0[i];
                                if (isSaveing )
                                {
                                    SaveQueue.Enqueue(value);
                                    bsc++;
                                    if (bsc == 100)
                                    {
                                        
                                        isSaveing = false;
                                        bsc = 0;
                                        
                                    }
                                    
                                }
              
                            }
                            batchNum++;
                            //batchupdate++;
                            //if(batchupdate>=5)
                            //{
                            //    Update_Graph();
                            //    batchupdate = 0;
                            //}
                            Update_Graph();
                            if (TimeDomain >= 2000)
                            {
                                TimeDomain = 0;
                                graph_buffer.Add(double.NaN, double.NaN);


                            }



                        }

                    }
                    Console.WriteLine($"[Server] Client disconnected.");
                    client.Close();
                    



                }
                catch (Exception ex) { Console.WriteLine($"[ERROR] {ex.Message}"); }

            }
           


        }
     

        private void btn_Serial_Con_Click(object sender, EventArgs e)
        {
            btnSCount++;
            if(btnSCount ==1)
            {
                try
                {

                    serialPort1.PortName = _FormSettings.Port;
                    serialPort1.BaudRate = _FormSettings.BaudRate;
                    serialPort1.Parity = (Parity)Enum.Parse(typeof(Parity), _FormSettings.Parity);
                    serialPort1.StopBits = (StopBits)Enum.Parse(typeof(StopBits), _FormSettings.StopBits);
                    serialPort1.DataBits = _FormSettings.DataBits;
                    serialPort1.Open();


                }
                catch (Exception err)
                {
                    MessageBox.Show(err.Message, "Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
                if (serialPort1.IsOpen)
                {

                    this.btn_Serial_Con.BackColor = System.Drawing.Color.Chartreuse;
                    this.btn_Serial_Con.Text = "Connected";
                    SerialIsRuning = true;
                    Receiver_Serial_Thread = new Thread(SerialLoop);
                    Receiver_Serial_Thread.IsBackground = true;
                    Receiver_Serial_Thread.Name = "ReceiveSerialPort";
                    Receiver_Serial_Thread.Start();

                }

            }
            if(btnSCount==2)
            {
                SerialIsRuning = false;
                btnSCount = 0;
                this.btn_Serial_Con.BackColor = System.Drawing.Color.Red;
                this.btn_Serial_Con.Text = "Disconnected";
                serialPort1.Close();
                Receiver_Serial_Thread.Join();
            }

            
        }

        private void SerialLoop()
        {

            AdcParams P = new AdcParams();
            while (SerialIsRuning)
            {

                int data_len = serialPort1.BytesToRead;
                byte[] data = new byte[200];
                if (data_len > 0)
                {
                    data_len = serialPort1.Read(data, 0, data.Length);

                    if (parser.Uart_Parser(data, data_len, out float[] Param, out int sn))
                    {

                        P.Frequency = Param[0];
                        P.Vmax = Param[1];
                        P.Vmin = Param[2];
                        P.Vpp = Param[3];
                        P.DutyCycle = Param[4];
                        P.RiseTime_us = Param[5];
                        P.FallTime_us = Param[6];
                        P.s=sn;

                    }
                    BeginInvoke(new Action(() => UpdateUI(P)));

                }



            }
        }
        void UpdateUI(AdcParams P)
        {
            label1.Text = $"Freq:{P.Frequency}Hz";
            label2.Text = $"Vmax:{P.Vmax}V";
            label3.Text = $"Vmin:{P.Vmin}V";
            label4.Text = $"VP-P:{P.Vpp}V";
            label5.Text = $"DutyCycle:{P.DutyCycle}%";
            label6.Text = $"RiseTime:{P.RiseTime_us}Us";
            label7.Text = $"FallTime:{P.FallTime_us}Us";
            label10.Text = $"Batch Number:{batchNum}";
            label11.Text = $"TCP_Status:{P.s}";

        }

        private void btnSettings_Click(object sender, EventArgs e)
        {

            _FormSettings.ShowDialog();


        }

        private void btn_Close_Click(object sender, EventArgs e)
        {
            Application.Exit();
        }

        private void panel5_MouseDown(object sender, MouseEventArgs e)
        {
            lastpoint=e.Location;

        }

        private void panel5_MouseMove(object sender, MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left)
            {
                this.Left += e.X - lastpoint.X;
                this.Top += e.Y - lastpoint.Y;
            }

        }

        private void btnBrowse_Click(object sender, EventArgs e)
        {
            saveFileDialog1.Filter = "Text File|.csv";
            //saveFileDialog1.Title = textBox_Path.Text;
            result = saveFileDialog1.ShowDialog();
            Writer = new StreamWriter(saveFileDialog1.FileName);
        }

        private void btnSave_Click(object sender, EventArgs e)
        {
            isSaveing = true;
            Thread File_Thread = new Thread(FileWriterLoop);
            File_Thread.IsBackground = true;
            File_Thread.Start();
        }

        private void FileWriterLoop()
        {
            while(isSaveing)
            {
                while(SaveQueue.TryDequeue(out ushort value))
                {
                    Writer.WriteLine("{0},{1}", "ADCIN0 :", value);
                    Writer.Flush();
                }
              


            }

        }
    }

}
       
