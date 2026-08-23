using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.IO.Ports;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace ADC_Monitoring
{
    public partial class FormSettings : Form
    {
       // ConnectionSettings _Settings = new ConnectionSettings();
        public FormSettings()
        {
            InitializeComponent();
        }


        public string Port { get; set; }
        public int BaudRate { get; set; }
        public int DataBits { get; set; }
        public string Parity { get; set; }
        public string StopBits { get; set; }
        public string ServerIP { get; set; }
        public int TcpPort { get; set; }


        private void button1_Click(object sender, EventArgs e)
        {
            this.Close();
        }

        private void button1_MouseEnter(object sender, EventArgs e)
        {
            button1.BackColor=Color.Red;

        }

        private void button1_MouseLeave(object sender, EventArgs e)
        {

            button1.UseVisualStyleBackColor = true;
            
        }

        private void ComPort_DropDown(object sender, EventArgs e)
        {
            ComPort.Items.Clear();
            string[] port = SerialPort.GetPortNames();
            ComPort.Items.AddRange(port);
        }

        private void btn_save_Click(object sender, EventArgs e)
        {


            Port = ComPort.Text;
            BaudRate = int.Parse(comBuadRate.Text);
            DataBits = int.Parse(comDataBits.Text);
            Parity = comParity.Text;
            StopBits = comStopBits.Text;
            ServerIP = txt_ServerIP.Text;
            TcpPort = int.Parse(txt_Port.Text);
            this.Close();


        }


}
}
