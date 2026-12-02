/*
 * Form2.cs
 * CS 346 — Multi-Connection Chat
 *
 * Author: Kevin Tieu
 *
 * Main chat window. Shows messages and sends new ones.
 */
using System;
using System.IO;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace GUIChat
{
    public partial class Form2 : Form
    {
        private const int WritePort = 3462;
        private const int ReadPort = 3463;
        private Thread receiveThread;
        private volatile bool running;

        /*
         * Form2
         * Build the chat window. Open the send and receive connections
         * to the server and start showing messages as they arrive.
         *
         * return nothing
         */
        public Form2()
        {
            InitializeComponent();
            Text = Form1.InputName;
                        Load += Form2_Load;
            FormClosed += Form2_FormClosed;
        }

        /*
         * Form2_Load
         * Start the receive loop after the window is on screen.
         *
         * sender - the form
         * e - the event arguments
         * return nothing
         */
        private void Form2_Load(object sender, EventArgs e)
        {
            running = true;
            receiveThread = new Thread(ReceiveLoop);
            receiveThread.IsBackground = true;
            receiveThread.Start();
        }

        /*
         * Form2_FormClosed
         * Stop the receive loop when the window closes.
         *
         * sender - the form
         * e - the event arguments
         * return nothing
         */
        private void Form2_FormClosed(object sender, FormClosedEventArgs e)
        {
            running = false;
            Application.Exit();
        }

        /*
         * textBox1_TextChanged
         * Placeholder handler for the first text box. No action is taken.
         *
         * sender - the control that raised the event
         * e - the event arguments
         * return nothing
         */
        private void textBox1_TextChanged(object sender, EventArgs e)
        {
        }

        /*
         * UsersOn_TextChanged
         * Placeholder handler for the users-online display. No action is taken.
         *
         * sender - the control that raised the event
         * e - the event arguments
         * return nothing
         */
        private void UsersOn_TextChanged(object sender, EventArgs e)
        {
        }

        /*
         * CommentBox_TextChanged
         * Placeholder handler for the comment box. No action is taken.
         *
         * sender - the control that raised the event
         * e - the event arguments
         * return nothing
         */
        private void CommentBox_TextChanged(object sender, EventArgs e)
        {
        }

        /*
         * ConfirmPost_Click
         * Send the typed message to the server receive port.
         *
         * sender - the control that raised the event
         * e - the event arguments
         * return nothing
         */
        private void ConfirmPost_Click(object sender, EventArgs e)
        {
            string message = CommentBox.Text.Trim();
            if (message.Length == 0)
            {
                return;
            }

            try
            {
                using (TcpClient client = new TcpClient(Form1.InputAddress, WritePort))
                using (BufferedStream stream = new BufferedStream(client.GetStream()))
                using (BinaryWriter writer = new BinaryWriter(stream))
                {
                    WriteText(writer, Form1.AuthKey);
                    WriteText(writer, message);
                    writer.Flush();
                }
                CommentBox.Clear();
            }
            catch (Exception ex)
            {
                MessageBox.Show("Could not send: " + ex.Message, "Error",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        /*
         * ReceiveLoop
         * Stay connected to the broadcast port and append each message.
         *
         * return nothing
         */
        private void ReceiveLoop()
        {
            try
            {
                using (TcpClient client = new TcpClient(Form1.InputAddress, ReadPort))
                using (BufferedStream stream = new BufferedStream(client.GetStream()))
                using (BinaryWriter writer = new BinaryWriter(stream))
                using (BinaryReader reader = new BinaryReader(stream))
                {
                    WriteText(writer, Form1.AuthKey);
                    writer.Flush();

                    while (running)
                    {
                        string name = ReadText(reader);
                        string message = ReadText(reader);
                        if (name == "*users")
                        {
                            ShowUsers(message);
                        }
                        else
                        {
                            AppendLine(name + ": " + message);
                        }
                    }
                }
            }
            catch (Exception)
            {
                if (running)
                {
                    AppendLine("Lost the server.");
                }
            }
        }

        /*
         * WriteText
         * Write a length and the UTF-8 bytes of a string.
         *
         * writer - the stream writer
         * text - the string to send
         * return nothing
         */
        private static void WriteText(BinaryWriter writer, string text)
        {
            byte[] bytes = Encoding.UTF8.GetBytes(text);
            writer.Write(IPAddress.HostToNetworkOrder(bytes.Length));
            writer.Write(bytes);
        }

        /*
         * ReadText
         * Read a length and the UTF-8 bytes of a string.
         *
         * reader - the stream reader
         * return the string
         */
        private static string ReadText(BinaryReader reader)
        {
            int length = IPAddress.NetworkToHostOrder(reader.ReadInt32());
            byte[] bytes = reader.ReadBytes(length);
            return Encoding.UTF8.GetString(bytes);
        }

        /*
         * ShowUsers
         * Put the connected names in the left box.
         *
         * names - the names, one per line
         * return nothing
         */
        private void ShowUsers(string names)
        {
            if (IsDisposed)
            {
                return;
            }
            BeginInvoke((Action)(() =>
            {
                UsersOn.Text = names.Replace("\n", Environment.NewLine);
            }));
        }

        /*
         * AppendLine
         * Add one line to the message box on the UI thread.
         *
         * line - the text to show
         * return nothing
         */
        private void AppendLine(string line)
        {
            if (IsDisposed)
            {
                return;
            }
            BeginInvoke((Action)(() =>
            {
                ReplyBox.AppendText(line + Environment.NewLine);
            }));
        }
    }
}
